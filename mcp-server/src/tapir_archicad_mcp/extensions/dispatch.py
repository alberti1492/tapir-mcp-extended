"""Serialize compatible MCP processes per local Archicad port; reentrant per thread."""
from contextlib import contextmanager
from threading import Lock, RLock, local
from pathlib import Path
import errno
import getpass
import os
import re
import tempfile
import time

_guard = Lock()
_locks: dict[int, RLock] = {}
_state = local()


@contextmanager
def port_lock(port: int):
    with _guard:
        lock = _locks.setdefault(port, RLock())
    with lock:
        depths = getattr(_state, "depths", None)
        if depths is None:
            depths = _state.depths = {}
        if depths.get(port, 0):
            depths[port] += 1
            try:
                yield
            finally:
                depths[port] -= 1
            return
        user = re.sub(r"[^a-zA-Z0-9_.-]", "_", getpass.getuser())
        folder = Path(tempfile.gettempdir()) / ("tapir-mcp-port-locks-" + user)
        folder.mkdir(mode=0o700, exist_ok=True)
        with (folder / f"{port}.lock").open("a+b") as handle:
            handle.seek(0, os.SEEK_END)
            if handle.tell() == 0:
                handle.write(b"0")
                handle.flush()
            handle.seek(0)
            if os.name == "nt":
                import msvcrt
                while True:
                    try:
                        msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
                        break
                    except OSError as error:
                        if error.errno not in {errno.EACCES, errno.EAGAIN, errno.EDEADLK}:
                            raise
                        time.sleep(0.05)
            else:
                import fcntl
                fcntl.flock(handle.fileno(), fcntl.LOCK_EX)
            depths[port] = 1
            try:
                yield
            finally:
                depths.pop(port, None)
                handle.seek(0)
                if os.name == "nt":
                    msvcrt.locking(handle.fileno(), msvcrt.LK_UNLCK, 1)
                else:
                    fcntl.flock(handle.fileno(), fcntl.LOCK_UN)
