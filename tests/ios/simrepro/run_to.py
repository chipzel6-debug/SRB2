#!/usr/bin/env python3
"""Run a command with a whole-process-group timeout and stream its output."""

import os
import signal
import subprocess
import sys
import threading


def main():
    timeout = int(sys.argv[1])
    cmd = sys.argv[2:]
    proc = subprocess.Popen(
        cmd,
        start_new_session=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )

    def reader():
        for line in iter(proc.stdout.readline, b""):
            sys.stdout.buffer.write(line)
            sys.stdout.buffer.flush()

    thread = threading.Thread(target=reader)
    thread.start()
    try:
        rc = proc.wait(timeout=timeout)
    except subprocess.TimeoutExpired:
        print("\n__TIMEOUT__ after %d seconds" % timeout, flush=True)
        try:
            os.killpg(proc.pid, signal.SIGKILL)
        except OSError:
            pass
        rc = 124
    thread.join(timeout=5)
    sys.exit(rc)


if __name__ == "__main__":
    main()
