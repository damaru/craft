# M6d1 build/link end-to-end tests.  The link tests use the runtime archives
# under $(B)/rt that the driver search finds in a development tree.

TEST_TARGETS += test-build

test-build: $(B)/craft libcraft rt-archives
	@sh tests/build/run.sh

.PHONY: test-build
