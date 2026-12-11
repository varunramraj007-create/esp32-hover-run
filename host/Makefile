# Laptop side of Hover Run.
#   make                 build ./player and libhover.so
#   python3 hover.py     play in a window (mouse = hand, click = swipe)
#   make previews        PNG screenshots + the showcase GIF in out/
CC       ?= gcc
CFLAGS   ?= -std=c11 -Wall -Wextra -Werror -O2
CORE     := ../components/hover_core
CPPFLAGS := -I$(CORE)/include -I.
CORE_SRC := $(wildcard $(CORE)/src/*.c) $(wildcard $(CORE)/assets/*.c)
HDRS     := $(wildcard *.h) $(wildcard $(CORE)/include/*.h) $(wildcard $(CORE)/src/*.h)

.PHONY: all previews clean
all: player libhover.so

player: player.c script.c png.c gif.c $(CORE_SRC) $(HDRS)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ player.c script.c png.c gif.c $(CORE_SRC)

libhover.so: hover_api.c $(CORE_SRC) $(HDRS)
	$(CC) $(CFLAGS) $(CPPFLAGS) -fPIC -shared -o $@ hover_api.c $(CORE_SRC)

previews: player | out
	./player --script scripts/tour.txt --out out \
	    --png-at 60 --png-at 150 --png-at 229 --png-at 268 --png-at 356 --png-at 486 \
	    --png-at 716 --png-at 816 --png-at 900 --png-at 1067 --png-at 1300 --png-at 1468
	./player --autopilot --seed 7 --metres 420 --png-end --out out
	./player --autopilot --seed 7 --metres 800 --png-end --out out
	./player --autopilot --seed 7 --clips 60,380,760 --gif out/hover-run.gif --gif-step 4

out:
	mkdir -p $@

clean:
	rm -rf player libhover.so out
