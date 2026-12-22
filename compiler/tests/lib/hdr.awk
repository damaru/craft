# hdr.awk — directive reader for .craft test files (testing.md §8, §11).
# Reads the leading // comment block; stops at the first line that does
# not start with //. Prints one KEY<TAB>VALUE line per "// KEY: VALUE"
# directive; repeated keys print repeated lines, in file order.
# Lines without a colon (bare "//", prose) are skipped.
# Usage: awk -f hdr.awk FILE   (or pipe a file on stdin)

$0 !~ /^\/\// { stop = 1 }
stop { next }
{
	line = substr($0, 3)		# drop the leading //
	sub(/^[ \t]+/, "", line)	# tolerate "//key: v"

	i = index(line, ":")
	if (i == 0) next		# no colon: not a directive

	key = substr(line, 1, i - 1)
	val = substr(line, i + 1)
	gsub(/^[ \t]+/, "", key); gsub(/[ \t]+$/, "", key)
	gsub(/^[ \t]+/, "", val); gsub(/[ \t]+$/, "", val)
	if (key == "") next		# "//: v" has no key

	printf "%s\t%s\n", key, val
}