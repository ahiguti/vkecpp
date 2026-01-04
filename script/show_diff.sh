#!/bin/bash

cd "`dirname "$0"`"

# APIラッパー生成スクリプト(*.py)は/usr/local/share/pxclib/script/の
# 下にあるものを使う。 ./ にあるのはコピー。
# 以下で差分がないかチェックする。

for i in castxml_generate_xml.py generate_px_wrapper.py; do
  diff -ur /usr/local/share/pxclib/script/"$i" ./"$i"
done
