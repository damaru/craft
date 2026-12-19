# M6c2 i02: intrinsic coverage check for the run-time intrinsic emitters.

TEST_TARGETS += test-intrin

test-intrin:
	@sh tests/emit/intrin_cov.sh

.PHONY: test-intrin
