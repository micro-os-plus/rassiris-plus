R=/Users/ilg/Work/rassiris
python3 gen.py out && python3 toasm.py out
for f in out/*.hex; do $R/build/felix-hex $f > log.txt; awk -f $R/tests/check-example.awk $f log.txt; done
for f in out/*.asm; do b=$(basename $f .asm); $R/build/assiris -a -o asm/$b.hex $f && awk -f $R/tests/compare-words.awk out/$b.hex asm/$b.hex; done
