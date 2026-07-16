export WEBOTS_HOME=/usr/local/webots

UAV_DIRS := $(addprefix uav,0 1 2 3 4 5 6 7)

.PHONY: all clean build

all: clean build

clean:
	@for dir in $(UAV_DIRS); do \
		echo "Cleaning $$dir..."; \
		$(MAKE) -C $$dir clean; \
	done

build:
	@for dir in $(UAV_DIRS); do \
		echo "Building $$dir..."; \
		$(MAKE) -C $$dir; \
	done

