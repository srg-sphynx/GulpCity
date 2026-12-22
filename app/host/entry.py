"""entry.py <app.hbapp>: the launcher enters every app in Thumb state, so the first instruction
must be a Thumb push. ARM code there restarts the iPod as soon as the app is opened."""
import struct
import sys


def entry_problem(app):
    offset = struct.unpack_from('<I', app, 4)[0]
    first = struct.unpack_from('<H', app, 24 + offset)[0]
    if first >> 8 != 0xb5 and first != 0xe92d:
        return 'error: the entry point is not Thumb code; opening this app would restart the iPod'
    return None


if __name__ == '__main__':
    problem = entry_problem(open(sys.argv[1], 'rb').read())
    if problem:
        sys.exit(problem)
    print('entry point: Thumb, OK')
