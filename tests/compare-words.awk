# Compares the words of two programs in the format of felix-hex.
#
#   awk -f compare-words.awk EXPECTED.hex ASSEMBLED.hex
#
# The two files must have the same words in the memory, from the address 40
# (64 in decimal), and the same start address; a place that is missing has
# the value 0. The registers are ignored, because the assembler does not set
# them, and so is the segment table, which only the assembled program has.

function number(digits,    i, value) {
  value = 0
  for (i = 1; i <= length(digits); ++i)
    value = value * 16 + index("0123456789ABCDEF", substr(digits, i, 1)) - 1
  return value
}

function fail(message) {
  printf "%s: %s\n", assembled, message
  failed = 1
}

FNR == 1 {
  ++file
  address = 4096
  if (file == 2)
    assembled = FILENAME
}

/; the segment table$/ { next }

{
  sub(/;.*/, "")
  for (i = 1; i <= NF; ++i)
    if ($i ~ /^@/)
      address = number(substr($i, 2))
    else if ($i ~ /^P=/)
      start[file] = number(substr($i, 3))
    else if ($i !~ /=/) {
      if (address >= 64) {
        word[file, address] = $i
        used[address] = 1
        ++words[file]
      }
      address += 4
    }
}

END {
  for (address in used) {
    expected = word[1, address] == "" ? "00000000" : word[1, address]
    actual = word[2, address] == "" ? "00000000" : word[2, address]
    if (expected != actual)
      fail(sprintf("%05X is %s instead of %s", address, actual, expected))
  }
  if (start[1] == "")
    start[1] = 4096
  if (start[1] != start[2])
    fail(sprintf("the start is %X instead of %X", start[2], start[1]))
  if (words[1] == 0 || words[2] == 0)
    fail("no words to compare")
  exit failed
}
