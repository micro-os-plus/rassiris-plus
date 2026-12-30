# Compares the output of felix-hex with the results written in the example.
#
#   felix-hex FILE | awk -f check-example.awk FILE -
#
# The results are in the comments of the example:
#
#   ... ; 1004  LD4,0  A1  | 01NN R0=FFFFFFFF
#       After the first execution of the instruction at this address, the
#       flags are Z=0, S=1, D and C unchanged, and R0 was written. An
#       instruction that must not write anything has only the flags.
#   ;          | 00004=00000001
#       The continuation of the previous line, when it is too long.
#   ;= R1=0000000F
#       The value at the end of the program, of a register or of a place in
#       the memory that the program wrote; a dot is a digit that may differ.
#   ;= STOP binary overflow
#       The program stops, with this message. By default, it must reach the
#       end.

function fail(message) {
  printf "%s: %s\n", example, message
  failed = 1
}

function matches(actual, pattern,    i) {
  if (length(actual) != length(pattern))
    return 0
  for (i = 1; i <= length(pattern); ++i)
    if (substr(pattern, i, 1) != "." \
        && substr(pattern, i, 1) != substr(actual, i, 1))
      return 0
  return 1
}

FNR == 1 { ++file; if (file == 1) example = FILENAME }

# The example.

file == 1 && /^;= / {
  text = substr($0, 4)
  if (text ~ /^STOP /)
    stop = substr(text, 6)
  else
    final[++finals] = text
  next
}

file == 1 && /^[0-9A-F]+ +; [0-9A-F]+ .*\| / {
  address = sprintf("%5s", $3)
  gsub(/ /, "0", address)
  text = $0
  sub(/^.*\| /, "", text)
  expected[address] = text
  ++lines
  next
}

# A line with a word, and without results, can also have them in the next one.

file == 1 && /^[0-9A-F]+ +; [0-9A-F]+ / {
  address = sprintf("%5s", $3)
  gsub(/ /, "0", address)
  next
}

file == 1 && /^; +\| / {
  text = $0
  sub(/^; +\| /, "", text)
  if (address in expected)
    text = expected[address] " " text
  expected[address] = text
  ++lines
  next
}

file == 1 { next }

# The trace: address, text, A=, ZSDC=, and then what was written.

/^[0-9A-F]+  .* A=[0-9A-F]+  ZSDC=/ {
  address = $1
  writes = ""
  for (i = 2; i <= NF && $i !~ /^ZSDC=/; ++i)
    ;
  flags = substr($i, 6)
  for (++i; i <= NF && $i != "STOP:"; ++i)
    if ($i ~ /=/) {
      writes = writes (writes == "" ? "" : " ") $i
      split($i, part, "=")
      last[part[1]] = part[2]
    }

  if ((address in expected) && !(address in executed)) {
    count = split(expected[address], want, " ")
    pattern = want[1]
    for (i = 1; i <= 4; ++i) {
      bit = substr(pattern, i, 1)
      if (bit == "N")
        bit = substr(before, i, 1)
      if (bit != substr(flags, i, 1)) {
        fail(address ": flags " flags " instead of " pattern)
        break
      }
    }
    text = want[2]
    for (i = 3; i <= count; ++i)
      text = text " " want[i]
    if (writes != text)
      fail(address ": wrote '" writes "' instead of '" text "'")
  }
  executed[address] = 1
  before = flags
  next
}

/ instructions, / {
  result = $0
  sub(/^[0-9]+ instructions, /, "", result)
}

/^R[0-9]+ *=/ {
  gsub(/ +=/, "=")
  for (i = 1; i <= NF; ++i) {
    split($i, part, "=")
    last[part[1]] = part[2]
  }
}

BEGIN { before = "0000" }

END {
  for (address in expected)
    if (!(address in executed))
      fail(address ": not executed")
  for (i = 1; i <= finals; ++i) {
    split(final[i], part, "=")
    if (!matches(last[part[1]], part[2]))
      fail(part[1] " is " last[part[1]] " instead of " part[2])
  }
  if (result != (stop == "" ? "reached the end" : "stopped: " stop))
    fail("the program " result)
  if (finals == 0 && lines == 0)
    fail("no results to compare")
  exit failed
}
