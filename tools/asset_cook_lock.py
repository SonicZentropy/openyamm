"""Cross-platform exclusive file lock for the asset cooks.

Builds of several sessions may run a cook at once (AGENTS.md's heavy-job discipline), so each output
root's cook takes one at a time. POSIX has fcntl.flock and Windows has msvcrt.locking; neither module
exists on the other platform, so the cooks share this one helper instead of three copies of the branch.

Both forms are advisory locks held by the file handle and released by the operating system when the
process ends, so a killed cook never leaves a stale lock behind and a later build cannot hang on one.

    from asset_cook_lock import exclusive_file_lock

    with exclusive_file_lock(receipts_path(output).with_suffix(".lock")):
        cook(...)
"""
import os
import time
from contextlib import contextmanager

try:
    import fcntl
except ImportError:
    fcntl = None

try:
    import msvcrt
except ImportError:
    msvcrt = None

if fcntl is None and msvcrt is None:
    raise RuntimeError("no file locking available on this platform")

# How long to wait between attempts at a non-blocking Windows lock. The cooks run for minutes, so the
# wait has to be unbounded: msvcrt.LK_LOCK itself retries for only about ten seconds and then raises.
LOCK_RETRY_SECONDS = 0.5
# Byte range the Windows lock covers. The lock file has no content; one byte at offset 0 is enough, and
# Windows permits locking a range that extends past the end of the file.
LOCK_BYTES = 1


@contextmanager
def exclusive_file_lock(path):
    """Hold an exclusive advisory lock on path until the block ends."""
    path.parent.mkdir(parents=True, exist_ok=True)

    # O_RDWR|O_CREAT, never O_TRUNC: a lock file holds no content, and truncating a byte range that
    # another cook has locked wedges the second cook inside open() on Windows, before it can retry.
    fd = os.open(path, os.O_RDWR | os.O_CREAT, 0o644)
    try:
        if fcntl is not None:
            fcntl.flock(fd, fcntl.LOCK_EX)
        else:
            while True:
                try:
                    msvcrt.locking(fd, msvcrt.LK_NBLCK, LOCK_BYTES)
                    break
                except OSError:
                    time.sleep(LOCK_RETRY_SECONDS)

        yield
    finally:
        # Closing the descriptor releases the lock on both platforms, and the OS also releases it if
        # the cook is killed, so a dead cook cannot leave a stale lock behind.
        os.close(fd)
