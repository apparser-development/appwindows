import time
from threading import Event, Thread
from tkinter import Tk

from .base import WindowCreator


class WindowsWindowCreator(WindowCreator):
    def __init__(self):
        self.__processes = []
        self.__threads = []
        self.__shutdown_events = []

    def create_window(self, title, width=400, height=300, x=100, y=100):
        shutdown_event = Event()

        def run_window():
            window = Tk()
            window.title(title)
            window.geometry(f"{width}x{height}+{x}+{y}")

            def poll_shutdown():
                if shutdown_event.is_set():
                    window.destroy()
                else:
                    window.after(50, poll_shutdown)

            window.update_idletasks()
            window.update()
            window.after(50, poll_shutdown)
            window.mainloop()

        thread = Thread(target=run_window, daemon=True)
        self.__shutdown_events.append(shutdown_event)
        self.__threads.append(thread)
        thread.start()
        time.sleep(0.5)

    def cleanup(self):
        for shutdown_event in self.__shutdown_events:
            shutdown_event.set()

        for thread in self.__threads:
            thread.join(timeout=2)

        remaining = [
            (shutdown_event, thread)
            for shutdown_event, thread in zip(self.__shutdown_events, self.__threads)
            if thread.is_alive()
        ]
        self.__shutdown_events = [shutdown_event for shutdown_event, _ in remaining]
        self.__threads = [thread for _, thread in remaining]
