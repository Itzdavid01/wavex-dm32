#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Runs machine code of the built radio image on the PC: the functions asked for, and all they call, are translated from the
image's own instructions to C (one C function for each), which a test links with. Only straight CPU code: no hardware.

  python3 tests/image/csky2c.py <objdump> <elf> <out.c> root,root,... [stub,stub,...]

A stub is a function of the image the test stands in for (void stub_<name>(void), on R[] and mem). An instruction this file does
not know stops the translation: nothing is guessed. Every call checks what the C-SKY ABI promises the caller: sp, r4-r11 and the
return address are as they were (image.h)."""
import re, subprocess, sys

objdump, elf, out, roots = sys.argv[1:5]
stubs = sys.argv[5].split(',') if len(sys.argv) > 5 and sys.argv[5] else []	# (then -v: who calls what)
dis = subprocess.run([objdump, '-d', '--no-show-raw-insn', elf], capture_output=True, text=True, check=True, errors='replace').stdout
ins, syms, order = {}, {}, []
for l in dis.split('\n'):
    m = re.match(r'([0-9a-f]+) <(.+)>:$', l)
    if m: a = int(m[1], 16); syms.setdefault(a, m[2]); order.append(a); continue
    m = re.match(r'\s*([0-9a-f]+):\t(\S+)\s*(.*)$', l)
    if m: ins[int(m[1], 16)] = (m[2], m[3].split('//')[0].strip())
addrs = sorted(ins); nxt = dict(zip(addrs, addrs[1:])); order = sorted(set(order))
fend = dict(zip(order, order[1:] + [addrs[-1] + 4]))
by = {n: a for a, n in syms.items()}
data = {}
for l in subprocess.run([objdump, '-s', '-j', '.text', elf], capture_output=True, text=True, check=True, errors='replace').stdout.split('\n'):
    m = re.match(r' ([0-9a-f]+) ((?:[0-9a-f]{2,8} ){1,4})', l)
    if m:
        b = bytes.fromhex(m[2].replace(' ', ''))
        for i, x in enumerate(b): data[int(m[1], 16) + i] = x
def word(a): return sum(data[a + i] << (8 * i) for i in range(4)) if a + 3 in data else -1

def die(a, why): sys.exit('csky2c: %x: %s %s: %s' % (a, *ins.get(a, ('?', '')), why))
def reg(x):
    x = x.strip()
    if x == 'sp': return 'R[14]'
    if x == 'lr': return 'R[15]'
    m = re.fullmatch(r'r(\d+)', x)
    if not m or int(m[1]) > 15: raise ValueError('register ' + x)     # (a ck803s has r0-r15; irq.S saves no others)
    return 'R[%s]' % m[1]
def num(x): return int(x.strip(), 0) & 0xFFFFFFFF
def isreg(x): return bool(re.fullmatch(r'\s*(r\d+|sp|lr)\s*', x))
def val(x): return reg(x) if isreg(x) else '0x%xu' % num(x)
def split(s): return [x.strip() for x in re.split(r',\s*(?![^()]*\))', s)] if s else []
def reglist(s):
    r = []
    for p in split(s):
        m = re.fullmatch(r'r(\d+)-r(\d+)', p)
        r += list(range(int(m[1]), int(m[2]) + 1)) if m else [int(reg(p)[2:-1])]
    return sorted(r)

BIN = {'addu': '+', 'addi': '+', 'subu': '-', 'subi': '-', 'and': '&', 'andi': '&', 'or': '|', 'ori': '|', 'xor': '^', 'xori': '^', 'mult': '*', 'mul.32': '*'}
CMP = {'cmpne': '!=', 'cmpnei': '!=', 'cmphs': '>=', 'cmphsi': '>='}
BR0 = {'bez': '==', 'bnez': '!=', 'blz': '<', 'blsz': '<=', 'bhz': '>', 'bhsz': '>='}
COND = {'t': 'C', 'f': '!C'}

def one(a, f, calls):
    """The C for the instruction at a, and where it can go in this function."""
    op, s = ins[a]; p = split(s); n = nxt[a]
    def goto(t):
        if f <= t < fend[f]: return 'goto L_%x;' % t, [t]
        if t in syms: calls.add(t); return '{ fn_%x(); return; }' % t, []    # a tail call
        die(a, 'jumps into the middle of another function')
    def d2(): return (reg(p[0]), val(p[0]), val(p[1])) if len(p) == 2 else (reg(p[0]), val(p[1]), val(p[2]))
    if op in BIN: d, x, y = d2(); return '%s = %s %s %s;' % (d, x, BIN[op], y), [n]
    if op in CMP: return 'C = %s %s %s;' % (val(p[0]), CMP[op], val(p[1])), [n]
    if op in ('cmplt', 'cmplti'): return 'C = (int32_t)%s < (int32_t)%s;' % (val(p[0]), val(p[1])), [n]
    if op == 'tst': return 'C = (%s & %s) != 0;' % (reg(p[0]), reg(p[1])), [n]
    if op in ('andn', 'andni'): d, x, y = d2(); return '%s = %s & ~%s;' % (d, x, y), [n]
    if op == 'nor': d, x, y = d2(); return '%s = ~(%s | %s);' % (d, x, y), [n]
    if op == 'not': return '%s = ~%s;' % (reg(p[0]), reg(p[-1])), [n]
    if op in ('mov', 'movi', 'lrw'): return '%s = %s;' % (reg(p[0]), val(p[1])), [n]
    if op == 'movih': return '%s = 0x%xu;' % (reg(p[0]), num(p[1]) << 16 & 0xFFFFFFFF), [n]
    if op == 'bmaski': k = num(p[1]); return '%s = 0x%xu;' % (reg(p[0]), (1 << (k or 32)) - 1), [n]
    if op == 'addc': d, x, y = d2(); return '{ uint64_t t = (uint64_t)%s + %s + C; %s = (uint32_t)t; C = t >> 32; }' % (x, y, d), [n]
    if op == 'subc': d, x, y = d2(); return '{ uint64_t t = (uint64_t)%s - %s - !C; %s = (uint32_t)t; C = !(t >> 63); }' % (x, y, d), [n]
    if op == 'divu': d, x, y = d2(); return '%s = udiv(%s, %s);' % (d, x, y), [n]
    if op == 'divs': d, x, y = d2(); return '%s = sdiv(%s, %s);' % (d, x, y), [n]
    if op in ('lsl', 'lsli', 'lsr', 'lsri', 'asr', 'asri', 'rotl', 'rotli'): d, x, y = d2(); return '%s = %s(%s, %s);' % (d, op[:4].rstrip('i'), x, y), [n]
    if op in ('zextb', 'zexth', 'sextb', 'sexth'):
        return '%s = (uint32_t)(%s)%s;' % (reg(p[0]), {'zextb': 'uint8_t', 'zexth': 'uint16_t', 'sextb': 'int8_t', 'sexth': 'int16_t'}[op], reg(p[-1])), [n]
    if op in ('zext', 'sext'): return '%s = %s(%s, %d, %d);' % (reg(p[0]), op, reg(p[1]), num(p[2]), num(p[3])), [n]
    if op == 'ins': return '%s = insbits(%s, %s, %d, %d);' % (reg(p[0]), reg(p[0]), reg(p[1]), num(p[2]), num(p[3])), [n]
    if op in ('bseti', 'bclri'): d, x, y = d2(); return '%s = %s %s;' % (d, x, ('| 1u << %s' if op == 'bseti' else '& ~(1u << %s)') % y), [n]
    if op == 'btsti': return 'C = %s >> %s & 1;' % (reg(p[0]), val(p[1])), [n]
    if op in ('ixh', 'ixw', 'ixd'): return '%s = %s + (%s << %d);' % (reg(p[0]), reg(p[1]), reg(p[2]), {'ixh': 1, 'ixw': 2, 'ixd': 3}[op]), [n]
    if op in ('ff1', 'ff0'): return '%s = ff1(%s%s);' % (reg(p[0]), '~' if op == 'ff0' else '', reg(p[-1])), [n]
    if op in ('mvc', 'mvcv'): return '%s = %sC;' % (reg(p[0]), '!' if op == 'mvcv' else ''), [n]
    m = re.fullmatch(r'(inc|dec|mov|clr)([tf])', op)
    if m:
        c = COND[m[2]]; d = reg(p[0])
        if m[1] == 'clr': return 'if (%s) %s = 0;' % (c, d), [n]
        if m[1] == 'mov': return 'if (%s) %s = %s;' % (c, d, reg(p[1])), [n]
        return 'if (%s) %s = %s %s %s;' % (c, d, reg(p[1]), '+' if m[1] == 'inc' else '-', val(p[2])), [n]
    m = re.fullmatch(r'(ld|st)(r?)\.(bs|hs|b|h|w)', op)
    if m:
        q = [x.strip() for x in p[1].strip('()').split(',')]
        if m[2]: b, x = q; i = x.split('<<'); ea = '%s + (%s << %d)' % (reg(b), reg(i[0]), int(i[1]) if len(i) > 1 else 0)
        else: ea = '%s + %s' % (reg(q[0]), val(q[1]))
        t = {'b': 'uint8_t', 'h': 'uint16_t', 'w': 'uint32_t', 'bs': 'int8_t', 'hs': 'int16_t'}[m[3]]
        return ('%s = (uint32_t)*(%s *)at(%s, sizeof(%s), 0);' if m[1] == 'ld' else '*(%2$s *)at(%3$s, sizeof(%2$s), 1) = (%2$s)%1$s;'.replace('%2$s', t).replace('%1$s', reg(p[0])).replace('%3$s', ea)) % (() if m[1] == 'st' else (reg(p[0]), t, ea, t)), [n]
    if op == 'push':
        r = reglist(s); return 'R[14] -= %d; ' % (4 * len(r)) + ' '.join('W(R[14] + %d) = R[%d];' % (4 * i, x) for i, x in enumerate(r)), [n]
    if op == 'pop':
        r = reglist(s); return ' '.join('R[%d] = W(R[14] + %d);' % (x, 4 * i) for i, x in enumerate(r)) + ' R[14] += %d; return;' % (4 * len(r)), []
    m = re.fullmatch(r'(ld|st)m', op)
    if m:
        r = reglist(p[0]); b = reg(p[1].strip('()')); L = 'uint32_t b = %s; ' % b
        return '{ ' + L + ' '.join(('R[%d] = W(b + %d);' if m[1] == 'ld' else 'W(b + %d) = R[%d];') % ((x, 4 * i) if m[1] == 'ld' else (4 * i, x)) for i, x in enumerate(r)) + ' }', [n]
    if op == 'bsr': t = num(p[0]); calls.add(t); return 'R[15] = 0x%x; CALL(fn_%x);' % (n, t), [n]
    if op == 'jsr': return '{ uint32_t t = %s; R[15] = 0x%x; CALLR(t); }' % (reg(p[0]), n), [n]
    if op == 'rts' or (op == 'jmp' and reg(p[0]) == 'R[15]'): return 'return;', []
    if op == 'jmp':     # a switch: its table is a list of addresses in this function, next to where an lrw of it points
        t = set()
        for b in addrs[addrs.index(f):]:
            if b >= fend[f]: break
            if ins[b][0] == 'lrw':
                k = num(split(ins[b][1])[1])
                while f <= word(k) < fend[f] and word(k) in ins: t.add(word(k)); k += 4
        if not t: return '{ uint32_t t = %s; indirect(t); return; }' % reg(p[0]), []    # a tail call through a pointer
        return 'switch (%s) { %s default: wild(%s); }' % (reg(p[0]), ' '.join('case 0x%x: goto L_%x;' % (x, x) for x in sorted(t)), reg(p[0])), sorted(t)
    if op in ('br', 'jbr'): return goto(num(p[0]))
    if op in ('bt', 'bf'): c, t = goto(num(p[0])); return 'if (%s) %s' % (COND[op[1]], c), t + [n]
    if op in BR0: c, t = goto(num(p[1])); return 'if ((int32_t)%s %s 0) %s' % (reg(p[0]), BR0[op], c), t + [n]
    if op == 'bkpt': return 'trapped(0x%x);' % a, []
    if op == 'mulsh': d, x, y = d2(); return '%s = (uint32_t)((int16_t)%s * (int16_t)%s);' % (d, x, y), [n]
    if op == 'abs': d, x = reg(p[0]), reg(p[-1]); return '%s = (int32_t)%s < 0 ? 0u - %s : %s;' % (d, x, x, x), [n]
    if op == 'nop': return ';', [n]
    die(a, 'not known here')

def function(f):
    calls, todo, code = set(), [f], {}
    while todo:
        a = todo.pop()
        if a in code: continue
        if a not in ins: die(a, 'not an instruction')
        try: code[a], to = one(a, f, calls)
        except (ValueError, IndexError) as e: die(a, e)
        todo += to
    b = ['static void fn_%x(void)\t// %s\n{\n\tgoto L_%x;' % (f, syms[f], f)]
    s = sorted(code)
    for i, a in enumerate(s):
        b.append('L_%x: %s' % (a, code[a]))
        n = nxt.get(a)
        if n in code and (i + 1 == len(s) or s[i + 1] != n): b.append('\tgoto L_%x;' % n)
    return '\n'.join(b) + '\n}\n', calls, {ins[a][0] for a in code}

todo, done, used = [], {}, set()
for r in roots.split(','):
    if r not in by: sys.exit('csky2c: no function %s in the image' % r)
    todo.append(by[r])
while todo:
    f = todo.pop()
    if f in done: continue
    if f not in syms: sys.exit('csky2c: a call to %x, which starts no function' % f)
    if syms[f] in stubs: done[f] = 'static void fn_%x(void) { stub_%s(); }\n' % (f, syms[f]); continue
    done[f], c, u = function(f)
    if '-v' in sys.argv: print(syms[f], '->', ' '.join(syms.get(x, '?') for x in sorted(c)))
    todo += sorted(c); used |= u
with open(out, 'w') as o:
    o.write('// made by csky2c.py from %s\n#include "image.h"\n' % elf)
    o.write(''.join('void stub_%s(void);\n' % s for s in sorted({syms[f] for f in done if syms[f] in stubs})))
    o.write(''.join('static void fn_%x(void);\n' % f for f in sorted(done)) + '\n' + '\n'.join(done[f] for f in sorted(done)))
    o.write('\nvoid indirect(uint32_t a) { switch (a) {\n' + ''.join('case 0x%x: fn_%x(); return;\n' % (f, f) for f in sorted(done)) + '} wild(a); }\n')
    names = subprocess.run([objdump, '-t', elf], capture_output=True, text=True, check=True).stdout
    o.write('uint32_t sym(const char *n)\n{\n' + ''.join('\tif (!strcmp(n, "%s")) return 0x%s;\n' % (m[2], m[1]) for m in re.finditer(r'^([0-9a-f]{8}) g.* (\w+)$', names, re.M)) + '\tprintf("FAIL no %s in the image\\n", n); exit(1);\n}\n')
print('%d functions of the image translated (%d instructions known: %s)' % (len([f for f in done if syms[f] not in stubs]), len(used), ' '.join(sorted(used))))
