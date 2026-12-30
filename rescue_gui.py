import argparse
import errno
import os
import queue
import stat
import subprocess
import termios
import threading
import tkinter as tk
from pathlib import Path
from tkinter import ttk, messagebox

# Project and communication directories
PROJECT = Path(__file__).resolve().parent
TEST_DIR = Path("/tmp/rescuelink-type-test")
LORA_DIR = PROJECT / "lora-center"

# Emergency type names matching protocol.h
EMERGENCY_TYPES = ["General", "Medical", "Fire", "Police", "Rescue"]


# Connect the GUI to the C control center
class CenterBridge:

    def __init__(self, binary, directory, uart_device=None):
        # Check if the control center executable exists
        if not binary.is_file():
            raise RuntimeError(f"Missing executable: {binary}")

        self.binary = binary
        self.directory = directory
        self.uart_device = uart_device

        # Select LoRa or FIFO communication
        self.transport = "LoRa / UART" if uart_device else "SSH / FIFO"

        # Create working and data directories
        self.directory.mkdir(parents=True, exist_ok=True)
        (directory / "data").mkdir(exist_ok=True)

        # Create named pipes for FIFO testing
        if not self.uart_device:
            for name in ("sos", "ack"):
                path = directory / name

                if not path.exists():
                    os.mkfifo(path)

                if not stat.S_ISFIFO(path.stat().st_mode):
                    raise RuntimeError(f"{path} is not a FIFO")

        self.log_path = directory / "data" / "center_gui.log"

        # Events used to control ACK blocking and thread shutdown
        self.block_ack = threading.Event()
        self.stop_event = threading.Event()

        # Queue for communication status updates
        self.events = queue.SimpleQueue()

        self.process = None

        # Run communication in a background thread
        self.thread = threading.Thread(target=self.run, daemon=True)
        self.thread.start()


    # Handle communication and reconnect after connection errors
    def run(self):
        while not self.stop_event.is_set():
            sos_fd = ack_fd = None
            process = None

            try:
                if self.uart_device:
                    self.events.put("Opening UART...")

                    # Open the UART device
                    sos_fd = os.open(
                        self.uart_device,
                        os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK
                    )

                    # Configure UART: 9600 baud, 8N1, no flow control
                    result = subprocess.run(
                        ["stty", "9600", "raw", "-echo", "cs8",
                         "-cstopb", "-parenb", "clocal", "cread",
                         "-crtscts", "-ixon", "-ixoff", "-ixany",
                         "min", "1", "time", "0"],
                        stdin=sos_fd, capture_output=True, text=True
                    )

                    if result.returncode != 0:
                        raise OSError(result.stderr.strip())

                    # Clear old UART data
                    termios.tcflush(sos_fd, termios.TCIOFLUSH)

                    # Use the same UART connection for sending ACK
                    ack_fd = os.dup(sos_fd)

                else:
                    # Open the SOS FIFO in non-blocking mode
                    self.events.put("Waiting for emergency station...")

                    sos_fd = os.open(self.directory / "sos",
                                     os.O_RDONLY | os.O_NONBLOCK)

                    # Wait until the station opens the ACK FIFO
                    while not self.stop_event.is_set():
                        try:
                            ack_fd = os.open(self.directory / "ack",
                                             os.O_WRONLY | os.O_NONBLOCK)
                            break

                        except OSError as error:
                            if error.errno != errno.ENXIO:
                                raise

                            self.stop_event.wait(0.1)

                if self.stop_event.is_set():
                    break

                # Use blocking input for the C control center
                os.set_blocking(sos_fd, True)

                # Run the C control center as a separate process
                with self.log_path.open("a", buffering=1) as log:

                    # stdin: incoming SOS messages
                    # stdout: outgoing ACK messages
                    # stderr: activity log
                    process = subprocess.Popen(
                        [str(self.binary)],
                        cwd=self.directory,
                        stdin=sos_fd,
                        stdout=subprocess.PIPE,
                        stderr=log
                    )

                    self.process = process

                    # The child process now has its own input descriptor
                    os.close(sos_fd)
                    sos_fd = None

                    if self.stop_event.is_set():
                        process.terminate()

                    # Report the active connection
                    if self.uart_device:
                        self.events.put(f"UART ready: {self.uart_device}")
                    else:
                        self.events.put("Station connected (FIFO)")

                    # Read ACK messages from the C process
                    for message in process.stdout:

                        if self.stop_event.is_set():
                            break

                        # Block ACK messages for failure testing
                        if self.block_ack.is_set():
                            print("[GUI] ACK blocked:", message.decode().strip(),
                                  file=log)

                        else:
                            # Forward ACK and handle partial writes
                            remaining = memoryview(message)

                            while remaining:
                                written = os.write(ack_fd, remaining)

                                if written == 0:
                                    raise OSError("ACK write failed")

                                remaining = remaining[written:]

                            print("[GUI] ACK forwarded:", message.decode().strip(),
                                  file=log)

            except OSError as error:
                # Report communication errors to the GUI
                self.events.put(f"Connection error: {error}")

            finally:
                # Stop and clean up the C control center process
                if process is not None:
                    if process.poll() is None:
                        process.terminate()

                        try:
                            process.wait(timeout=2)
                        except subprocess.TimeoutExpired:
                            process.kill()
                            process.wait()

                    if process.stdout is not None:
                        process.stdout.close()

                self.process = None

                # Close communication file descriptors
                if sos_fd is not None:
                    os.close(sos_fd)

                if ack_fd is not None:
                    os.close(ack_fd)

            # Wait before reconnecting
            self.stop_event.wait(0.5)


    # Stop communication and release resources
    def close(self):
        self.stop_event.set()

        process = self.process

        if process is not None and process.poll() is None:
            process.terminate()

        # Wait up to three seconds for the thread
        self.thread.join(timeout=3)


# Control Center graphical user interface
class RescueGUI:

    def __init__(self, root, bridge):
        self.root = root
        self.bridge = bridge

        # Files containing received and handled messages
        self.log_path = bridge.directory / "data" / "emergency.log"
        self.handled_path = bridge.directory / "data" / "handled.log"

        # Load previously handled message IDs
        self.handled = set()

        if self.handled_path.exists():
            self.handled = set(self.handled_path.read_text().split())

        # Configure the main window
        root.title("RescueLink - Control Center")
        root.geometry("900x570")
        root.minsize(750, 450)
        root.protocol("WM_DELETE_WINDOW", self.close)

        frame = ttk.Frame(root, padding=16)
        frame.pack(fill="both", expand=True)

        # Application title
        ttk.Label(frame, text="RescueLink",
                  font=("Sans", 22, "bold")).pack(anchor="w")
        ttk.Label(frame, text="Emergency Control Center").pack(anchor="w")

        # Connection status
        self.connection = ttk.Label(frame, text="Starting...")
        self.connection.pack(anchor="w", pady=(8, 0))

        # ACK controls
        controls = ttk.Frame(frame)
        controls.pack(fill="x", pady=12)

        self.ack_status = ttk.Label(
            controls, text="ACK Enabled", foreground="green"
        )
        self.ack_status.pack(side="left")

        self.ack_button = ttk.Button(
            controls, text="Block ACK", command=self.toggle_ack
        )
        self.ack_button.pack(side="left", padx=12)

        # Display the active communication method
        ttk.Label(controls, text=f"Transport: {bridge.transport}").pack(side="right")

        # Separate open emergencies from handled emergencies
        self.notebook = ttk.Notebook(frame)
        self.notebook.pack(fill="both", expand=True)

        self.open_tab = ttk.Frame(self.notebook, padding=8)
        self.handled_tab = ttk.Frame(self.notebook, padding=8)

        self.notebook.add(self.open_tab, text="Open (0)")
        self.notebook.add(self.handled_tab, text="Handled (0)")

        # Create message tables
        self.open_table = self.create_table(self.open_tab)
        self.handled_table = self.create_table(self.handled_tab)

        ttk.Button(self.open_tab, text="Mark as handled",
                   command=self.mark_handled).pack(anchor="e", pady=8)

        # Activity log display
        ttk.Label(frame, text="Activity log").pack(anchor="w")

        self.activity = tk.Text(frame, height=7, wrap="word", state="disabled")
        self.activity.pack(fill="both", expand=True)

        self.last_log = ""

        # Start automatic GUI updates
        self.refresh()


    # Create a table for emergency messages
    def create_table(self, parent):
        columns = ("id", "type", "people", "gps")

        table = ttk.Treeview(parent, columns=columns,
                             show="headings", height=9)

        # Configure column titles and widths
        for column, title, width in [
            ("id", "Message ID", 90),
            ("type", "Emergency Type", 150),
            ("people", "People", 75),
            ("gps", "GPS", 240)
        ]:
            table.heading(column, text=title)
            table.column(column, width=width, anchor="center")

        table.pack(fill="both", expand=True)

        return table


    # Update the message counters in each tab
    def update_counts(self):
        self.notebook.tab(
            self.open_tab,
            text=f"Open ({len(self.open_table.get_children())})"
        )

        self.notebook.tab(
            self.handled_tab,
            text=f"Handled ({len(self.handled_table.get_children())})"
        )


    # Place a message in the correct table
    def place_message(self, msg_id, values):
        if msg_id in self.handled:
            target = self.handled_table
            other = self.open_table
        else:
            target = self.open_table
            other = self.handled_table

        # Remove the message from the other table
        if other.exists(msg_id):
            other.delete(msg_id)

        # Update existing messages instead of creating duplicate rows
        if target.exists(msg_id):
            target.item(msg_id, values=values)
        else:
            target.insert("", 0, iid=msg_id, values=values)


    # Enable or block ACK messages for testing
    def toggle_ack(self):
        if self.bridge.block_ack.is_set():
            self.bridge.block_ack.clear()
            self.ack_status.config(text="ACK Enabled", foreground="green")
            self.ack_button.config(text="Block ACK")
        else:
            self.bridge.block_ack.set()
            self.ack_status.config(text="ACK Blocked", foreground="red")
            self.ack_button.config(text="Enable ACK")


    # Refresh messages, connection status and activity log
    def refresh(self):

        # All GUI updates run in the main thread
        try:
            while True:
                self.connection.config(text=self.bridge.events.get_nowait())

        except queue.Empty:
            pass

        # Read emergency messages saved by the C control center
        if self.log_path.exists():
            with self.log_path.open() as file:
                for line in file:

                    fields = line.split()

                    # Accept SOS records with six or seven fields
                    if len(fields) not in (6, 7) or fields[0] != "1":
                        continue

                    msg_id, people = fields[1], fields[2]

                    # Support old messages without emergency type
                    try:
                        type_id = int(fields[6]) if len(fields) == 7 else 0
                    except ValueError:
                        continue

                    # Validate the emergency type
                    if not 0 <= type_id < len(EMERGENCY_TYPES):
                        continue

                    # Display GPS coordinates if available
                    gps = "Unavailable"

                    if fields[3] == "1":
                        gps = f"{fields[4]}, {fields[5]}"

                    # Prepare the table row
                    values = (msg_id, EMERGENCY_TYPES[type_id],
                              people, gps)

                    self.place_message(msg_id, values)

        self.update_counts()

        # Display the last 30 lines of the activity log
        if self.bridge.log_path.exists():
            log = "\n".join(self.bridge.log_path.read_text().splitlines()[-30:])

            # Update only when the log changes
            if log != self.last_log:
                self.activity.config(state="normal")
                self.activity.delete("1.0", "end")
                self.activity.insert("end", log)
                self.activity.see("end")
                self.activity.config(state="disabled")

                self.last_log = log

        # Refresh again after 300 milliseconds
        self.root.after(300, self.refresh)


    # Move the selected emergency to the handled tab
    def mark_handled(self):
        selected = self.open_table.selection()

        if not selected:
            messagebox.showinfo("RescueLink", "Select an emergency first.")
            return

        msg_id = selected[0]
        values = self.open_table.item(msg_id, "values")

        if msg_id not in self.handled:
            try:
                # Save the handled ID for future runs
                with self.handled_path.open("a") as file:
                    file.write(msg_id + "\n")

            except OSError as error:
                messagebox.showerror("RescueLink", str(error))
                return

            self.handled.add(msg_id)

        # Move the message and update counters
        self.place_message(msg_id, values)
        self.update_counts()


    # Close communication before destroying the GUI
    def close(self):
        self.bridge.close()
        self.root.destroy()


# Main program
if __name__ == "__main__":

    # Read optional command line argument for UART
    parser = argparse.ArgumentParser()
    parser.add_argument("--uart", help="UART device path")
    args = parser.parse_args()

    # Select the working directory according to transport
    directory = LORA_DIR if args.uart else TEST_DIR

    # Create the main GUI window
    root = tk.Tk()

    try:
        # Start communication with the C control center
        bridge = CenterBridge(
            PROJECT / "bin" / "rescue_center",
            directory, args.uart
        )

    except (OSError, RuntimeError) as error:
        messagebox.showerror("RescueLink", str(error))
        root.destroy()

    else:
        # Start the graphical user interface
        RescueGUI(root, bridge)
        root.mainloop()
