#!/bin/sh
set -eu
./scratch-plan fixtures/steady.plan | diff - fixtures/steady.expected
./scratch-plan - --stats < fixtures/steady.plan | diff - fixtures/steady.expected
