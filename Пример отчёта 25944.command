#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ ! -f "$project_dir/attendance-example-25944.sqlite" ]; then
    exec /usr/bin/open -n "$project_dir/build/attendance.app" --args --demo
fi
exec /usr/bin/open -n "$project_dir/build/attendance.app" --args --database "$project_dir/attendance-example-25944.sqlite"
