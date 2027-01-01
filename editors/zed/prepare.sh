#!/bin/sh
# Makes build/zed, the folder Zed installs the extension from (`make zed`).
#
# Zed takes a grammar from a git repository, so the one in
# editors/tree-sitter-c-like goes into a small repository of its own,
# build/zed-grammar, and the extension in build/zed names it. Run it again
# after a change, then "Rebuild" the extension in Zed.
set -e
cd "$(dirname "$0")/../.."
root=$(pwd -P)

mkdir -p build/zed build/zed-grammar/src/tree_sitter
cp -R editors/zed/extension.toml editors/zed/Cargo.toml editors/zed/src editors/zed/languages build/zed/
cp LICENSE build/zed/LICENSE

cp editors/tree-sitter-c-like/src/parser.c build/zed-grammar/src/
cp editors/tree-sitter-c-like/src/tree_sitter/*.h build/zed-grammar/src/tree_sitter/
cd build/zed-grammar
[ -d .git ] || git init -q .
git add -A
git -c user.name=c-like -c user.email=c-like@localhost -c commit.gpgsign=false \
    commit -q -m "grammar" 2>/dev/null >/dev/null || true      # (nothing new: the same commit)
rev=$(git rev-parse HEAD)
cd "$root"

cat >>build/zed/extension.toml <<END

[grammars.c_like]
repository = "file://$root/build/zed-grammar"
rev = "$rev"
END
echo "In Zed: the command \"zed: install dev extension\", and this folder:"
echo "$root/build/zed"
