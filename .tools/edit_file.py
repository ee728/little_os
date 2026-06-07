#!/usr/bin/env python3
"""edit_file.py — write a file from base64 content or stdin.

Usage:
    python3 edit_file.py <path>                   (reads content from stdin)
    python3 edit_file.py <path> -b <base64_str>   (decode base64 content)

Examples:
    echo "hello" | python3 edit_file.py /tmp/x.txt
    python3 edit_file.py /tmp/x.txt -b aGVsbG8K
"""
import sys, base64, os

def main():
    if len(sys.argv) < 2:
        print("Usage: edit_file.py <path> [-b base64_content]", file=sys.stderr)
        sys.exit(1)

    path = sys.argv[1]
    content = None

    if len(sys.argv) >= 4 and sys.argv[2] == "-b":
        content = base64.b64decode(sys.argv[3]).decode("utf-8")
    else:
        content = sys.stdin.read()

    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, "w") as f:
        f.write(content)

if __name__ == "__main__":
    main()