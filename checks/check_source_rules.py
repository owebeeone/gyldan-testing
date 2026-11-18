"""Lexical C++ rule check: comments/strings excluded, balanced conditions inspected."""
from pathlib import Path
import re
import sys

root = Path(sys.argv[1])
sources = sorted([*(root/'include').rglob('*.h'), *(root/'tests').rglob('*.h'), *(root/'tests').rglob('*.cpp')])
if not sources:
    raise SystemExit('No C++ sources to check')

tokenizer = re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|(?:u8|u|U|L)?R"([^ ()\\\t\r\n]{0,16})\([\s\S]*?\)\1"|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|[^\s]', re.M)
errors = []
for path in sources:
    text = path.read_text(encoding='utf-8')
    tokens = []
    for match in tokenizer.finditer(text):
        value = match.group()
        if value.startswith(('//', '/*')) or '"' in value or value.startswith("'"):
            continue
        tokens.append((value, match.start()))
    brace_owners = []
    do_body_end = None
    for i, (token, offset) in enumerate(tokens):
        if token == '{':
            brace_owners.append(tokens[i - 1][0] if i else '')
        elif token == '}' and brace_owners:
            if brace_owners.pop() == 'do':
                do_body_end = i
        if token == '#' and i + 1 < len(tokens) and tokens[i+1][0] in {'if','ifdef','ifndef','elif','else','endif','elifdef','elifndef'}:
            errors.append(f'{path}:{text.count(chr(10),0,offset)+1}: preprocessor conditional')
        if token in {'else', 'do'}:
            if i + 1 < len(tokens) and tokens[i+1][0] != '{' and not (token == 'else' and tokens[i+1][0] == 'if'):
                errors.append(f'{path}:{text.count(chr(10),0,offset)+1}: unbraced {token}')
        if token not in {'if','for','while'} or (i and tokens[i-1][0] == '#'):
            continue
        start = i + 1
        if tokens[start][0] == 'constexpr':
            start += 1
        if tokens[start][0] != '(':
            continue
        nesting, cursor = 1, start + 1
        while cursor < len(tokens) and nesting:
            nesting += (tokens[cursor][0] == '(') - (tokens[cursor][0] == ')')
            cursor += 1
        next_token = tokens[cursor][0] if cursor < len(tokens) else ''
        trailing_do = token == 'while' and do_body_end == i - 1 and next_token == ';'
        if next_token != '{' and not trailing_do:
            errors.append(f'{path}:{text.count(chr(10),0,offset)+1}: unbraced {token}')
if errors:
    raise SystemExit('\n'.join(errors))
print(f'Checked {len(sources)} C++ files: braced control flow, no conditional compilation')
