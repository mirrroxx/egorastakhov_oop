#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
exec /usr/bin/open -n "$project_dir/build/attendance.app" --args --database "$project_dir/attendance-example-25944.sqlite"
