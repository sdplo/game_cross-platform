# lisp_eval(env, lisp_parse(lisp_scan("(+ 1 2)"))) -> 3
# ['(', '+', '1', '2', ')']
# (f a_1 a_2 ...)


import argparse
import math
import operator
import random
import re
from collections import ChainMap
from functools import reduce
from itertools import repeat
from reprlib import recursive_repr

try:
    import tkinter as tk
except ImportError:
    tk = None


class IncompleteInput(SyntaxError):
    """The reader ran out of tokens while reading an expression."""


class Symbol(str):
    """A Lisp identifier, distinct from a string value."""


class Vector:
    """A fixed-length Lisp vector backed by a Python list."""

    def __init__(self, items):
        self.items = list(items)


INTERPRETER_ERRORS = (
    SyntaxError, TypeError, ValueError, NameError, IndexError, ArithmeticError, RuntimeError,
    OSError
)
if tk is not None:
    INTERPRETER_ERRORS += (tk.TclError,)


TOKEN = re.compile(r""";[^\r\n]*|"(?:[^"\\]|\\[\s\S])*"|[()'"]|[^\s()'";]+""")
STRING_ESCAPES = {"n": "\n", "r": "\r", "t": "\t", '"': '"', "\\": "\\"}
STRING_OUTPUT = str.maketrans({value: "\\" + key for key, value in STRING_ESCAPES.items()})


def lisp_scan(source):
    return [token for token in TOKEN.findall(source) if not token.startswith(';')]


def unescape_string(match):
    char = match[1]
    if char not in STRING_ESCAPES:
        raise SyntaxError(f"unknown string escape: {match[0]!r}")
    return STRING_ESCAPES[char]


def atom(token):
    if token == '"':
        raise IncompleteInput("missing closing double quote")
    if token.startswith('"'):
        return re.sub(r"\\([\s\S])", unescape_string, token[1:-1])
    if token == "#t":
        return True
    if token == "#f":
        return False
    for convert in (int, float):
        try:
            return convert(token)
        except ValueError:
            pass
    return Symbol(token)


def lisp_parse(tokens, nested=False):
    ast = []
    while len(tokens):
        token = tokens.pop(0)
        if token == '(':
            expr = lisp_parse(tokens, nested=True)
        elif token == ')':
            if nested:
                return ast
            raise SyntaxError("unexpected ')'")
        elif token == "'":
            expr = [Symbol('quote'), lisp_parse(tokens)]
        else:
            expr = atom(token)
        if not nested:
            return expr
        ast.append(expr)
    if nested:
        raise IncompleteInput("missing ')'")
    raise IncompleteInput("expected an expression")


def lisp_read_all(source):
    tokens = lisp_scan(source)
    while tokens:
        yield lisp_parse(tokens)



def subtract(first, *rest):
    return reduce(operator.sub, rest, first) if rest else -first


def divide(first, *rest):
    return reduce(operator.truediv, rest, first) if rest else 1 / first


def comparison(compare):
    def compare_chain(first, second, *rest):
        values = (first, second, *rest)
        return all(compare(a, b) for a, b in zip(values, values[1:]))

    return compare_chain


def numeric(operation):
    def checked(*args):
        if any(type(arg) not in (int, float) for arg in args):
            raise TypeError("expected numeric arguments")
        return operation(*args)

    return checked


def display(value):
    if type(value) not in (int, float, str):
        raise TypeError("display expects a number or a string")
    print(value, end="")


def read_data(filename):
    if type(filename) is not str:
        raise TypeError("read-data expects a filename string")
    with open(filename, encoding="utf-8") as source:
        try:
            data = list(lisp_read_all(source.read()))
        except IncompleteInput as error:
            raise SyntaxError(f"{filename}: {error}") from None
    if len(data) != 1:
        raise SyntaxError("read-data expects exactly one datum")
    return data[0]


def assq(key, entries):
    if not isinstance(key, Symbol) or not isinstance(entries, list):
        raise TypeError("assq expects a symbol and an association list")
    for entry in entries:
        if not isinstance(entry, list) or not entry:
            raise TypeError("assq expects nonempty lists as entries")
        if isinstance(entry[0], Symbol) and entry[0] == key:
            return entry
    return False


def cadr(items):
    if not isinstance(items, list) or len(items) < 2:
        raise TypeError("cadr expects a list with at least two elements")
    return items[1]


def make_vector(length, fill=0):
    if type(length) is not int or length < 0:
        raise ValueError("make-vector expects a nonnegative integer length")
    return Vector(repeat(fill, length))


def vector_items(vector):
    if not isinstance(vector, Vector):
        raise TypeError("expected a vector")
    return vector.items


def check_vector_index(items, index):
    if type(index) is not int:
        raise TypeError("vector index must be an integer")
    if not 0 <= index < len(items):
        raise IndexError("vector index out of range")


def vector_ref(vector, index):
    items = vector_items(vector)
    check_vector_index(items, index)
    return items[index]


def vector_set(vector, index, value):
    items = vector_items(vector)
    check_vector_index(items, index)
    items[index] = value


def vector_length(vector):
    return len(vector_items(vector))


def vector_map(env, proc, vector):
    if not callable(proc):
        raise TypeError("map expects a procedure")
    return Vector(lisp_apply(env, proc, (item,)) for item in vector_items(vector))


def vector_filter(env, predicate, vector):
    if not callable(predicate):
        raise TypeError("filter expects a procedure")
    return Vector(
        item for item in vector_items(vector)
        if lisp_apply(env, predicate, (item,)) is not False
    )


def write_ascii(code):
    if type(code) is not int:
        raise TypeError("write-ascii expects an integer ASCII code")
    if not 0 <= code <= 127:
        raise ValueError("write-ascii expects an ASCII code from 0 to 127")
    print(chr(code), end="")


def rnd(limit):
    if type(limit) is not int or limit <= 0:
        raise ValueError("rnd expects a positive integer")
    return random.randrange(limit)


def make_window():
    if tk is None:
        raise RuntimeError("tkinter is unavailable in this Python installation")
    window = tk.Tk()
    window.title("Lispy")
    return window


def make_canvas(window, width, height, background):
    if tk is None or not isinstance(window, tk.Tk):
        raise TypeError("make-canvas expects a window as its first argument")
    canvas = tk.Canvas(
        window, width=width, height=height, bg=background,
        borderwidth=0, highlightthickness=0
    )
    canvas.pack()
    return canvas


def draw_point(canvas, x, y, color):
    if tk is None or not isinstance(canvas, tk.Canvas):
        raise TypeError("point expects a canvas as its first argument")
    canvas.create_rectangle(x, y, x + 1, y + 1, fill=color, outline="")


def draw_oval(canvas, left, top, right, bottom, color):
    if tk is None or not isinstance(canvas, tk.Canvas):
        raise TypeError("oval expects a canvas as its first argument")
    canvas.create_oval(left, top, right, bottom, fill=color, outline="")


def draw_circle(canvas, x, y, radius, color):
    draw_oval(canvas, x - radius, y - radius, x + radius, y + radius, color)


def window_update(window):
    if tk is None or not isinstance(window, tk.Tk):
        raise TypeError("update expects a window")
    window.update()


def window_mainloop(window):
    if tk is None or not isinstance(window, tk.Tk):
        raise TypeError("mainloop expects a window")
    window.mainloop()


def primitive(func):
    def call(env, *args):
        return func(*args)
    return call


def define(env, name, expr):
    if not isinstance(name, Symbol):
        raise SyntaxError("expected (define name expression)")
    env[name] = lisp_eval(env, expr)


PRIMS = {
    '+': primitive(numeric(lambda *a: sum(a))),
    '-': primitive(numeric(subtract)),
    '*': primitive(numeric(lambda *a: math.prod(a))),
    '/': primitive(numeric(divide)),
    '=': primitive(numeric(comparison(operator.eq))),
    '<': primitive(numeric(comparison(operator.lt))),
    '>': primitive(numeric(comparison(operator.gt))),
    '<=': primitive(numeric(comparison(operator.le))),
    '>=': primitive(numeric(comparison(operator.ge))),
    'begin': lambda e, *a: a[-1] if a else None,
    'display': primitive(display),
    'write-ascii': primitive(write_ascii),
    'rnd': primitive(rnd),
    'make-window': primitive(make_window),
    'make-canvas': primitive(make_canvas),
    'point': primitive(draw_point),
    'circle': primitive(draw_circle),
    'oval': primitive(draw_oval),
    'update': primitive(window_update),
    'mainloop': primitive(window_mainloop),
    'read-data': primitive(read_data),
    'assq': primitive(assq),
    'cadr': primitive(cadr),
    'vector': primitive(lambda *items: Vector(items)),
    'make-vector': primitive(make_vector),
    'vector-ref': primitive(vector_ref),
    'vector-set!': primitive(vector_set),
    'vector-length': primitive(vector_length),
    'map': vector_map,
    'filter': vector_filter,
}


def lisp_lambda(env, params, expr):
    if not isinstance(params, list):
        raise SyntaxError("expected (lambda (parameters ...) body)")
    if any(not isinstance(p, Symbol) or p == '.' for p in params):
        raise SyntaxError("expected parameter names")
    if len(set(params)) != len(params):
        raise SyntaxError("duplicate parameter")

    def func(call_env, *args):
        if len(args) != len(params):
            raise TypeError(f"expected {len(params)} arguments, got {len(args)}")
        local = lisp_scope(env, dict(zip(params, args)))
        return lisp_eval(local, expr)
    return func


def lisp_scope(env, bindings):
    if isinstance(env, ChainMap):
        return env.new_child(bindings)
    return ChainMap(bindings, env)


def lisp_quote(env, datum):
    return datum


def lisp_if(env, *args):
    if len(args) != 3:
        raise SyntaxError("expected (if test consequent alternate)")
    test, consequent, alternate = args
    branch = alternate if lisp_eval(env, test) is False else consequent
    return lisp_eval(env, branch)


def lisp_set(env, name, expr):
    if not isinstance(name, Symbol):
        raise SyntaxError("expected (set! name expression)")
    scopes = env.maps if isinstance(env, ChainMap) else (env,)
    for scope in scopes:
        if name in scope:
            scope[name] = lisp_eval(env, expr)
            return
    raise NameError(f"unbound symbol: {name}")


def lisp_for(env, *args):
    syntax = "expected (for (counter start end) body ...)"
    if len(args) < 2 or not isinstance(args[0], list) or len(args[0]) != 3:
        raise SyntaxError(syntax)
    (counter, start, end), *body = args
    if not isinstance(counter, Symbol) or counter == '.':
        raise SyntaxError(syntax)
    first, stop = lisp_eval(env, start), lisp_eval(env, end)
    if type(first) is not int or type(stop) is not int:
        raise TypeError("for expects integer bounds")
    for index in range(first, stop):
        local = lisp_scope(env, {counter: index})
        for expr in body:
            lisp_eval(local, expr)


MACRO = {
    'lambda': lisp_lambda,
    'define': define,
    'quote': lisp_quote,
    'if': lisp_if,
    'set!': lisp_set,
    'for': lisp_for,
}


def lisp_eval(env, expr):
    if isinstance(expr, list):
        if not expr:
            raise SyntaxError("empty procedure call")
        func, *args = expr
        if isinstance(func, Symbol) and func in MACRO:
            return MACRO[func](env, *args)
        func = lisp_eval(env, func)
        return lisp_apply(env, func, [lisp_eval(env, arg) for arg in args])
    elif isinstance(expr, Symbol):
        if expr not in env:
            raise NameError(f"unbound symbol: {expr}")
        return env[expr]
    else:
        return expr


def lisp_apply(env, func, args):
    if not callable(func):
        raise TypeError("expected a procedure")
    return func(env, *args)


@recursive_repr(fillvalue="#<cycle>")
def scheme_str(value):
    if isinstance(value, bool):
        return "#t" if value else "#f"
    if isinstance(value, list):
        return "(" + " ".join(map(scheme_str, value)) + ")"
    if isinstance(value, Vector):
        return "#(" + " ".join(map(scheme_str, value.items)) + ")"
    if type(value) is str:
        return '"' + value.translate(STRING_OUTPUT) + '"'
    if callable(value):
        return "#<procedure>"
    return str(value)


def print_result(expr, env):
    result = lisp_eval(env, expr)
    if result is not None:
        print(scheme_str(result))


def run(source, env):
    for expr in lisp_read_all(source):
        print_result(expr, env)


def repl(env):
    pending = []
    while True:
        try:
            prompt = "... " if pending else "lispy> "
            pending.append(input(prompt))
            expressions = list(lisp_read_all("\n".join(pending)))
            pending.clear()
            for expr in expressions:
                if expr == ["exit"] and isinstance(expr[0], Symbol):
                    return
                print_result(expr, env)
        except IncompleteInput:
            continue
        except (EOFError, KeyboardInterrupt):
            print()
            return
        except INTERPRETER_ERRORS as error:
            pending.clear()
            print(f"Error: {error}")


def main():
    parser = argparse.ArgumentParser(description="Lecture Lisp interpreter")
    parser.add_argument("file", nargs="?", help="UTF-8 Scheme source file")
    args = parser.parse_args()
    env = PRIMS.copy()
    if args.file is not None:
        try:
            with open(args.file, encoding="utf-8") as source:
                run(source.read(), env)
        except INTERPRETER_ERRORS as error:
            parser.exit(1, f"Error: {error}\n")
        return

    repl(env)


if __name__ == "__main__":
    main()
