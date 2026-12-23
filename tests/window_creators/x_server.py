import time
import subprocess
import re

from .base import WindowCreator


class XServerWindowCreator(WindowCreator):
    def __init__(self):
        self.__processes = []
        self.__threads = []
        self.__windows = []

    def create_window(self, title, width=400, height=300, x=100, y=100):
        cmd = [
            'yad',
            '--title', title,
            '--width', str(width),
            '--height', str(height),
            '--posx', str(x),
            '--posy', str(y),
            '--text', 'Test Window',
            '--button', 'Close:0',
            '--buttons-layout', 'center',
            '--geometry', f'{width}x{height}+{x}+{y}',
            '--undecorated=false',
            '--skip-taskbar',
            '--sticky',
            '--on-top',
            '--center'
        ]
        proc = subprocess.Popen(
            cmd,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            start_new_session=True
        )
        self.__processes.append(proc)

        # A fixed delay can expire before yad has mapped its window on a busy
        # Xvfb runner. Wait for the specific window and report startup failures
        # instead of letting the finder test fail with an empty result.
        deadline = time.monotonic() + 10
        title_pattern = f'^{re.escape(title)}$'
        while time.monotonic() < deadline:
            if proc.poll() is not None:
                stderr = proc.stderr.read().decode(errors='replace') if proc.stderr else ''
                raise RuntimeError(
                    f"yad exited before creating window {title!r} "
                    f"(exit code {proc.returncode}): {stderr}"
                )
            result = subprocess.run(
                ['xdotool', 'search', '--name', title_pattern],
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
                check=False,
            )
            if result.returncode == 0:
                return
            time.sleep(0.1)

        raise TimeoutError(f"Timed out waiting for yad window {title!r}")

    def cleanup(self):
        for proc in self.__processes:
            proc.terminate()
            proc.wait(timeout=1)
            if proc.poll() is None:
                proc.kill()

        subprocess.run(['pkill', '-f', 'yad'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
