#!/usr/bin/env bash
# Compare ./ft_ls with the system ls (LC_ALL=C, as the subject asks).
# For each test: stdout, stderr and exit code must be identical
# ("ls:" is replaced by "ft_ls:" in the error messages of ls).
#
# Usage: make test            all the tests
#        make test VALGRIND=1 also check memory leaks with valgrind

export LC_ALL=C
cd "$(dirname "$0")/.." || exit 1

FT_LS=./ft_ls
GREEN='\033[32m'; RED='\033[31m'; CYAN='\033[36m'; GREY='\033[90m'; RESET='\033[0m'
PASS=0
FAIL=0

if [ ! -x "$FT_LS" ]; then
	echo "ft_ls not found: run make first"
	exit 1
fi

# ------------------------------------------------------------------------------
#  Sandbox: every kind of file the subject talks about
# ------------------------------------------------------------------------------
SANDBOX=$(mktemp -d /tmp/ft_ls_tests.XXXXXX)
cleanup() {
	chmod -R u+rwx "${SANDBOX:?}" 2>/dev/null
	rm -rf "${SANDBOX:?}"
}
trap cleanup EXIT

S=$SANDBOX
mkdir -p "$S/dir/sub/deep" "$S/dir/.hidden_dir" "$S/empty" "$S/noperm" "$S/dir2"
echo "hello" > "$S/dir/file"
echo "abc" > "$S/dir/Upper"
touch "$S/dir/.hidden" "$S/dir/sub/inside" "$S/dir/sub/deep/deeper" "$S/dir2/z"
touch -d "2020-03-04 05:06" "$S/dir/old_file"            # > 6 months: year shown
touch -d "2099-01-01 00:00" "$S/dir/future_file"         # in the future: year shown
touch -d "2024-01-01 10:00" "$S/dir/sub"
touch -d "2025-01-01 10:00" "$S/dir/file"
ln -s file "$S/dir/link_to_file"
ln -s sub "$S/dir/link_to_dir"
ln -s /nonexistent "$S/dir/broken_link"
ln -s "$S/dir/sub" "$S/link_dir_arg"
mkfifo "$S/dir/fifo"
truncate -s 3G "$S/dir/big_file"                         # > 2 GB
mkdir -p "$S/perm"
touch "$S/perm/suid" "$S/perm/suid_noexec" "$S/perm/sgid" "$S/perm/sgid_noexec" \
	"$S/perm/sticky_noexec" "$S/perm/all"
mkdir -p "$S/perm/sticky_dir" "$S/perm/sgid_dir"
chmod 4755 "$S/perm/suid"
chmod 4644 "$S/perm/suid_noexec"
chmod 2755 "$S/perm/sgid"
chmod 2644 "$S/perm/sgid_noexec"
chmod 1777 "$S/perm/sticky_dir"
chmod 1644 "$S/perm/sticky_noexec"
chmod 2775 "$S/perm/sgid_dir"
chmod 7000 "$S/perm/all"
touch "$S/noperm/secret"
chmod 000 "$S/noperm"
for i in 1 2 3; do touch -d "2025-0$i-01" "$S/dir2/t$i"; done

# ------------------------------------------------------------------------------
#  Test helpers
# ------------------------------------------------------------------------------
section() {
	printf "\n${CYAN}== %s ==${RESET}\n" "$1"
}

# t "description" args...
t() {
	local desc=$1; shift
	local out_ft out_ls err_ft err_ls code_ft code_ls
	out_ft=$("$FT_LS" "$@" 2>"$S.err_ft"); code_ft=$?
	out_ls=$(ls "$@" 2>"$S.err_ls"); code_ls=$?
	err_ft=$(cat "$S.err_ft")
	err_ls=$(sed 's/^ls:/ft_ls:/' "$S.err_ls")
	if [ "$out_ft" == "$out_ls" ] && [ "$err_ft" == "$err_ls" ] && [ $code_ft -eq $code_ls ]; then
		PASS=$((PASS + 1))
		printf "  ${GREEN}OK${RESET}  %-45s ${GREY}ls %s${RESET}\n" "$desc" "$(short "$@")"
	else
		FAIL=$((FAIL + 1))
		printf "  ${RED}KO${RESET}  %-45s ${GREY}ls %s${RESET}\n" "$desc" "$(short "$@")"
		[ $code_ft -ne $code_ls ] && echo "      exit code: ft_ls=$code_ft ls=$code_ls"
		[ "$out_ft" != "$out_ls" ] && diff <(echo "$out_ft") <(echo "$out_ls") \
			| head -10 | sed 's/^/      /'
		[ "$err_ft" != "$err_ls" ] && printf "      stderr ft_ls: %s\n      stderr ls:    %s\n" \
			"$err_ft" "$err_ls"
	fi
}

# Invalid options: the second line differs on purpose
# (ls says "Try 'ls --help'", ft_ls prints a usage line), so only the first
# line of stderr, the empty stdout and the exit code are compared.
t_option_error() {
	local desc=$1; shift
	local out_ft err_ft err_ls code_ft code_ls
	out_ft=$("$FT_LS" "$@" 2>"$S.err_ft"); code_ft=$?
	ls "$@" >/dev/null 2>"$S.err_ls"; code_ls=$?
	err_ft=$(head -1 "$S.err_ft")
	err_ls=$(head -1 "$S.err_ls" | sed 's/^ls:/ft_ls:/')
	if [ -z "$out_ft" ] && [ "$err_ft" == "$err_ls" ] && [ $code_ft -eq $code_ls ]; then
		PASS=$((PASS + 1))
		printf "  ${GREEN}OK${RESET}  %-45s ${GREY}%s${RESET}\n" "$desc" "$err_ft"
	else
		FAIL=$((FAIL + 1))
		printf "  ${RED}KO${RESET}  %-45s\n" "$desc"
		printf "      ft_ls: %s (exit %d)\n      ls:    %s (exit %d)\n" \
			"$err_ft" $code_ft "$err_ls" $code_ls
	fi
}

# Shorten the sandbox path in the displayed command
short() {
	echo "$*" | sed "s|$S|\$S|g"
}

# ------------------------------------------------------------------------------
#  Tests (order of the subject: -l -R -a -r -t, errors, display)
# ------------------------------------------------------------------------------
section "Basic: no argument, a file, a folder"
t "no argument"
t "a file"                       "$S/dir/file"
t "a folder"                     "$S/dir"
t "several files and folders"    "$S/dir/file" "$S/dir2" "$S/dir/Upper" "$S/empty"
t "empty folder"                 "$S/empty"

section "-a"
t "-a no argument"               -a
t "-a folder (hidden files)"     -a "$S/dir"

section "-l"
t "-l no argument"               -l
t "-l a file"                    -l "$S/dir/file"
t "-l a folder"                  -l "$S/dir"
t "-l several files and folders" -l "$S/dir/file" "$S/dir2" "$S/dir/Upper"
t "-l file older than 6 months"  -l "$S/dir/old_file"
t "-l file in the future"        -l "$S/dir/future_file"
t "-l file bigger than 2 GB"     -l "$S/dir/big_file"
t "-l /etc"                      -l /etc
t "-l /usr/bin"                  -l /usr/bin

section "Symbolic links"
t "-l link to a file"            -l "$S/dir/link_to_file"
t "-l link to a folder"          -l "$S/dir/link_to_dir"
t "-l broken link"               -l "$S/dir/broken_link"
t "link to a folder as argument" "$S/link_dir_arg"
t "-l link to a folder as arg"   -l "$S/link_dir_arg"
t "broken link as argument"      "$S/dir/broken_link"

section "setuid / setgid / sticky bit"
t "-l special bits"              -l "$S/perm"
t "-la / (/tmp is sticky)"      -la /

section "Special files"
t "-l fifo"                      -l "$S/dir/fifo"
t "-l character devices"         -l /dev/null /dev/zero /dev/tty /dev/random
BLOCK_DEV=$(find /dev -maxdepth 1 -type b 2>/dev/null | head -1)
[ -n "$BLOCK_DEV" ] && t "-l block device"           -l "$BLOCK_DEV"

section "-r"
t "-r folder"                    -r "$S/dir"
t "-r several files/folders"     -r "$S/dir/file" "$S/dir2" "$S/dir/Upper" "$S/empty"

section "-t"
t "-t folder"                    -t "$S/dir2"
t "-t several files/folders"     -t "$S/dir/old_file" "$S/dir2" "$S/dir/file" "$S/dir"
t "-lt folder"                   -lt "$S/dir"

section "-R"
t "-R folder"                    -R "$S/dir"
t "-R no argument"               -R
t "-Ra (does not loop on . ..)"  -Ra "$S/dir"
t "-lR /etc"                     -lR /etc

section "Multiple options"
t "-l -t (separated)"            -l -t "$S/dir"
t "-lt (grouped)"                -lt "$S/dir"
t "-l -a -R -r -t"               -l -a -R -r -t "$S/dir"
t "-laRrt"                       -laRrt "$S/dir"
t "-rt several files/folders"    -rt "$S/dir/old_file" "$S/dir2" "$S/dir/file" "$S/dir"
t "options after the file"       "$S/dir" -l
t "-- ends the options"          -l -- "$S/dir"

section "Errors"
t "nonexistent file"             "$S/nope"
t "nonexistent + existing"       "$S/nope" "$S/dir/file" "$S/nope2" "$S/dir2"
t "inaccessible folder"          "$S/noperm"
t "-l inaccessible folder"       -l "$S/noperm"
t "-R with inaccessible folder"  -R "$S"
t "file named -"                 -
t_option_error "invalid option"         -z
t_option_error "invalid option grouped" -lz
t_option_error "unrecognized long option" --foo

# ------------------------------------------------------------------------------
#  Memory leaks (optional)
# ------------------------------------------------------------------------------
if [ "$VALGRIND" = "1" ]; then
	section "Memory leaks (valgrind)"
	if ! command -v valgrind >/dev/null; then
		echo "  valgrind is not installed"
	else
		for args in "" "-laRrt $S/dir" "-l $S/nope $S/dir/file $S/dir2" \
			"-R $S" "-z" "-l $S/link_dir_arg $S/dir/broken_link"; do
			# shellcheck disable=SC2086
			if valgrind --leak-check=full --show-leak-kinds=all \
				--errors-for-leak-kinds=all --error-exitcode=42 \
				"$FT_LS" $args >/dev/null 2>"$S.vg"; [ $? -ne 42 ]; then
				PASS=$((PASS + 1))
				printf "  ${GREEN}OK${RESET}  %-45s\n" "ft_ls $(short "$args")"
			else
				FAIL=$((FAIL + 1))
				printf "  ${RED}KO${RESET}  %-45s\n" "ft_ls $(short "$args")"
				grep -E "definitely|indirectly|Invalid" "$S.vg" | head -5 | sed 's/^/      /'
			fi
		done
	fi
fi

# ------------------------------------------------------------------------------
printf "\n${CYAN}== Result ==${RESET}\n"
if [ $FAIL -eq 0 ]; then
	printf "  ${GREEN}%d / %d tests OK${RESET}\n" $PASS $((PASS + FAIL))
else
	printf "  ${RED}%d / %d tests KO${RESET}\n" $FAIL $((PASS + FAIL))
fi
[ $FAIL -eq 0 ]
