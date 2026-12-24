# SPDX-License-Identifier: GPL-3.0-or-later
# rust.mk: the compiler's assembly (LLVM) with only instructions that are known to run on the radio's chip. LLVM and the GNU
# assembler both say a ck803s has jsri, ixd, clrt, clrf and ldr.bs, but nothing that runs on this chip uses them: neither GCC's
# code for WaveX nor Baofeng's own firmware. Each becomes instructions both of those use. Anything else of the kind stops the build (OK, below).
# usage: awk -f ck803s.awk callid.s callid.s   (twice: the first time for the names in the pools)
BEGIN {
	n = split("abs addc addi addu and andi andni asr asri bez bf bhsz bhz blsz blz bmaski bnez br bseti bsr bt btsti cmphs cmphsi cmplt cmplti cmpne cmpnei " \
		"dect decf divs divu inct incf ins ixh ixw jmp jsr ld.b ld.h ld.hs ld.bs ld.w ldr.b ldr.h ldr.hs ldr.w ldm stm lrw lsl lsli lsr lsri mov movf movi movih movt mulsh mult mvc mvcv " \
		"nop nor not or ori pop push rotli rts sext sextb sexth st.b st.h st.w str.b str.h str.w subc subi subu tst xor xori zext zextb zexth bclri clrc setc", a, " ")
	for (i = 1; i <= n; i++) OK[a[i]] = 1
}
FNR == 1 { pass++ }
pass == 1 { if (/^\.LCPI[0-9_]+:/) lab = substr($1, 1, length($1) - 1); else if (lab != "" && $1 == ".long") { name[lab] = $2; lab = "" } else if (!/^[ \t]*\./) lab = ""; next }
{ op = $1; base = op; sub(/^[a-z]+(16|32)/, "&", base); match(base, /(16|32)/); if (RSTART) base = substr(base, 1, RSTART - 1) substr(base, RSTART + RLENGTH) }
base == "jsri" { l = $2; gsub(/[][]/, "", l); if (!(l in name)) bad(); print "\tbsr32\t" name[l]; next }
base == "clrt" || base == "clrf" { print "\tb" (base == "clrt" ? "f" : "t") "16\t.LK" ++k "\n\tmovi32\t" $2 ", 0\n.LK" k ":"; next }
base == "ixd" { z = $2; x = $3; y = $4; sub(/,/, "", z); sub(/,/, "", x); if (z == x) bad(); print "\tlsli32\t" z ", " y ", 3\n\taddu32\t" z ", " z ", " x; next }
base == "ldr.bs" { z = $2; sub(/,/, "", z); sub(/\.bs/, ".b"); print; print "\tsextb32\t" z ", " z; next }
op ~ /^[a-z]/ && op !~ /:/ && !(base in OK) { bad() }
{ print }
function bad() { print "ck803s.awk: not known to run on the chip: " $0 > "/dev/stderr"; exit 1 }
