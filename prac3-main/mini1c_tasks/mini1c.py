# Разработка интерпретатора 1С на языке Python.
#
# 1. Транслятор - средство перевода текста
# программы с одного языка программирования
# на другой. Примеры трансляторов:
# - TypeScript > JavaScript (TSC),
# - C > Assembly Language (gcc),
# - C > Web Assembler (Emscripten),
# - C > JavaScript (Emscripten).
# КОД -> КОД
#
# 2. Интепретатор - транслятор в результат.
# Примеры:
# - Интерпретатор Lua,
# - Интерпретатор Python.
# КОД -> РЕЗУЛЬТАТ
#
# 3. Компилятор - транслятор текста программы
# на языке высокого уровня в машинный код
# (Assembly Language, Common Intermediate
#  Language и др.).
# КОД -> МАШИННЫЙ КОД

# Процесс интерпретации:
# СТРОКА -> ТОКЕНЫ -> ДЕРЕВО СИНТАКСИСА -> РЕЗУЛЬТАТ
#
# 1. Лексический анализ (токенизация).
#    СТРОКА -> ТОКЕНЫ
# Пример: "A = 10;" -> [ID, EQ, NUM, SCOL]
#
# 2. Синтаксический анализ (разбор).
#    ТОКЕНЫ -> ДЕРЕВО СИНТАКСИСА
# Пример: [ID, EQ, NUM, SCOL] -> ('assign', 'a', 10)
#
# 3. Интерпретация дерева синтаксиса.
#    ДЕРЕВО СИНТАКСИСА -> РЕЗУЛЬТАТ
# Пример: ('assign', 'a', 10) -> {"a": 10}
#
# Библиотека sly для языка Python:
# https://github.com/dabeaz/sly
# Документация к библиотеке sly:
# https://sly.readthedocs.io/en/latest/

import argparse
import math
import operator
import sys
from datetime import datetime
from pathlib import Path

from sly import Lexer, Parser


class Mini1CError(Exception):
    pass


class FunctionReturn(Exception):
    def __init__(self, value):
        super().__init__()
        self.value = value


class LoopBreak(Exception):
    pass


class LoopContinue(Exception):
    pass


def name_key(name):
    return name.casefold()


class Mini1CLexer(Lexer):
    tokens = {
        ID, EQ, NUM, SCOL, STR, PROC, ENDPROC, LB, RB, COMMA,
        PLUS, MINUS, TIMES, DIVIDE, LT, LE, GT, GE, NE,
        IF, THEN, ELSEIF, ELSE, ENDIF, FUNC, ENDFUNC, RETURN,
        FOR, TO, WHILE, LOOP, ENDLOOP, BREAK, CONTINUE,
        NEW, EACH, IN, DOT, LSQ, RSQ,
    }
    reserved = {
        "процедура": "PROC", "конецпроцедуры": "ENDPROC",
        "если": "IF", "тогда": "THEN", "иначеесли": "ELSEIF",
        "иначе": "ELSE", "конецесли": "ENDIF",
        "функция": "FUNC", "конецфункции": "ENDFUNC", "возврат": "RETURN",
        "для": "FOR", "по": "TO", "пока": "WHILE", "цикл": "LOOP",
        "конеццикла": "ENDLOOP", "прервать": "BREAK", "продолжить": "CONTINUE",
        "новый": "NEW", "каждого": "EACH", "из": "IN",
    }
    LB = r'\('
    RB = r'\)'
    EQ = r'='
    SCOL = r';'
    COMMA = r','
    PLUS = r'\+'
    MINUS = r'-'
    TIMES = r'\*'
    LE = r'<='
    GE = r'>='
    NE = r'<>'
    LT = r'<'
    GT = r'>'
    DOT = r'\.'
    LSQ = r'\['
    RSQ = r'\]'
    ignore_comment = r'//[^\r\n]*'
    DIVIDE = r'/'
    ignore_spaces = r'[ \t]+'

    @_(r'[a-zA-Zа-яА-ЯёЁ_][a-zA-Zа-яА-ЯёЁ_0-9]*')
    def ID(self, token):
        token.type = self.reserved.get(name_key(token.value), "ID")
        return token

    @_(r'[0-9]+(?:\.[0-9]+)?')
    def NUM(self, token):
        token.value = float(token.value) if "." in token.value else int(token.value)
        return token

    @_('"(?:[^"]|"")*"|\'[^\']*\'')
    def STR(self, token):
        raw = token.value
        token.value = raw[1:-1].replace('""', '"') if raw[0] == '"' else raw[1:-1]
        self.lineno += raw.count("\n")
        return token

    @_(r'(?:\r\n|\n|\r)+')
    def ignore_newline(self, token):
        self.lineno += token.value.replace("\r\n", "\n").replace("\r", "\n").count("\n")

    def error(self, token):
        raise Mini1CError(f"Строка {token.lineno}: неожиданный символ {token.value[0]!r}")


class Mini1CParser(Parser):
    tokens = Mini1CLexer.tokens
    start = "module"
    precedence = (
        ("nonassoc", "EQ", "NE", "LT", "LE", "GT", "GE"),
        ("left", "PLUS", "MINUS"),
        ("left", "TIMES", "DIVIDE"),
        ("right", "UMINUS"),
    )

    @_('module_items instruction', 'module_items')
    def module(self, p):
        declarations = []
        statements = []
        for item in p.module_items:
            target = declarations if item[0] in ("proc", "func") else statements
            target.append(item)
        if len(p) == 2:
            statements.append(p.instruction)
        return ("block", declarations, statements)

    @_('module_items module_item')
    def module_items(self, p):
        p.module_items.append(p.module_item)
        return p.module_items

    @_('')
    def module_items(self, p):
        return []

    @_('procedure', 'procedure SCOL', 'statement')
    def module_item(self, p):
        return p[0]

    @_('{ procedure } body')
    def block(self, p):
        return ('block', p.procedure, p.body)

    @_('statements instruction', 'statements')
    def body(self, p):
        if len(p) == 2:
            p.statements.append(p.instruction)
        return p.statements

    @_('statements statement')
    def statements(self, p):
        p.statements.append(p.statement)
        return p.statements

    @_('')
    def statements(self, p):
        return []

    @_('PROC ID LB parameters RB block ENDPROC')
    def procedure(self, p):
        return ('proc', p.ID, p.parameters, p.block)

    @_('FUNC ID LB parameters RB block ENDFUNC')
    def procedure(self, p):
        return ('func', p.ID, p.parameters, p.block)

    @_('ID { COMMA ID }')
    def parameters(self, p):
        return [p.ID0] + p.ID1

    @_('')
    def parameters(self, p):
        return []

    @_('value { COMMA value }')
    def arguments(self, p):
        return [p.value0] + p.value1

    @_('')
    def arguments(self, p):
        return []

    @_('instruction SCOL')
    def statement(self, p):
        return p.instruction

    @_('ID EQ value')
    def instruction(self, p):
        return ('assign', p.ID, p.value)

    @_('call', 'method_call')
    def instruction(self, p):
        return p[0]

    @_('RETURN value')
    def instruction(self, p):
        return ('return', p.value)

    @_('index_access EQ value')
    def instruction(self, p):
        return ('index_assign', p.index_access, p.value)

    @_('IF value THEN body { elseif_branch } [ else_branch ] ENDIF')
    def instruction(self, p):
        return ('if', [(p.value, p.body)] + p.elseif_branch, p.else_branch or [])

    @_('ELSEIF value THEN body')
    def elseif_branch(self, p):
        return (p.value, p.body)

    @_('ELSE body')
    def else_branch(self, p):
        return p.body

    @_('FOR ID EQ value TO value LOOP body ENDLOOP')
    def instruction(self, p):
        return ('for', p.ID, p.value0, p.value1, p.body)

    @_('WHILE value LOOP body ENDLOOP')
    def instruction(self, p):
        return ('while', p.value, p.body)

    @_('FOR EACH ID IN value LOOP body ENDLOOP')
    def instruction(self, p):
        return ('foreach', p.ID, p.value, p.body)

    @_('BREAK')
    def instruction(self, p):
        return ('break',)

    @_('CONTINUE')
    def instruction(self, p):
        return ('continue',)

    @_(
        'value PLUS value', 'value MINUS value', 'value TIMES value', 'value DIVIDE value',
        'value EQ value', 'value NE value', 'value LT value', 'value LE value',
        'value GT value', 'value GE value',
    )
    def value(self, p):
        return ('binary', p[1], p.value0, p.value1)

    @_('MINUS value %prec UMINUS')
    def value(self, p):
        return ('negate', p.value)

    @_('postfix')
    def value(self, p):
        return p.postfix

    @_('ID')
    def postfix(self, p):
        return ('var', p.ID)

    @_('NUM')
    def postfix(self, p):
        return ('number', p.NUM)

    @_('STR')
    def postfix(self, p):
        return ('str', p.STR)

    @_('LB value RB')
    def postfix(self, p):
        return p.value

    @_('call', 'method_call', 'index_access', 'new_array')
    def postfix(self, p):
        return p[0]

    @_('ID LB arguments RB')
    def call(self, p):
        return ('call', p.ID, p.arguments)

    @_('postfix DOT ID LB arguments RB')
    def method_call(self, p):
        return ('method', p.postfix, p.ID, p.arguments)

    @_('postfix LSQ value RSQ')
    def index_access(self, p):
        return ('index', p.postfix, p.value)

    @_('NEW ID [ LB arguments RB ]')
    def new_array(self, p):
        if name_key(p.ID) != "массив":
            raise Mini1CError(f"Неизвестный тип для Новый: {p.ID!r}")
        return ('new_array', p.arguments or [])

    def error(self, token):
        if token is None:
            raise Mini1CError("Неожиданный конец программы")
        raise Mini1CError(f"Строка {token.lineno}: неожиданный токен {token.value!r}")


def nonnegative_integer(value, label):
    if type(value) is int and value >= 0:
        return value
    if type(value) is float and value >= 0 and value.is_integer():
        return int(value)
    raise Mini1CError(f"{label} должен быть неотрицательным целым числом")


class Array:
    def __init__(self, size=0):
        self.items = [None] * size

    def __str__(self):
        return "Массив"

    def checked_index(self, value):
        index = nonnegative_integer(value, "Индекс")
        if index >= len(self.items):
            raise Mini1CError(f"Индекс {index} вне границ массива длины {len(self.items)}")
        return index

    def add(self, value):
        self.items.append(value)

    def count(self):
        return len(self.items)

    def get(self, index):
        return self.items[self.checked_index(index)]

    def set(self, index, value):
        self.items[self.checked_index(index)] = value

    def insert(self, index, value):
        position = nonnegative_integer(index, "Индекс")
        if position > len(self.items):
            self.items.extend([None] * (position - len(self.items)))
        self.items.insert(position, value)

    def delete(self, index):
        del self.items[self.checked_index(index)]


ARRAY_METHODS = {
    "добавить": (1, Array.add), "количество": (0, Array.count),
    "получить": (1, Array.get), "установить": (2, Array.set),
    "вставить": (2, Array.insert), "удалить": (1, Array.delete),
}


def message(value):
    if isinstance(value, datetime):
        value = value.strftime("%d.%m.%Y %H:%M:%S")
    elif isinstance(value, bool):
        value = "Истина" if value else "Ложь"
    elif value is None:
        value = "Неопределено"
    print(value)


def current_date():
    return datetime.now()


def day_of_week(value):
    if not isinstance(value, datetime):
        raise Mini1CError("ДеньНедели ожидает значение типа Дата")
    return value.isoweekday()


SYSTEM_FUNCTIONS = {
    "сообщить": (1, message), "текущаядата": (0, current_date),
    "деньнедели": (1, day_of_week),
}
ARITHMETIC = {"+": operator.add, "-": operator.sub, "*": operator.mul, "/": operator.truediv}
ORDERING = {"<": operator.lt, "<=": operator.le, ">": operator.gt, ">=": operator.ge}


def binary(symbol, left, right):
    if symbol in ("=", "<>"):
        equal = isinstance(left, bool) == isinstance(right, bool) and left == right
        return equal if symbol == "=" else not equal
    numbers = type(left) in (int, float) and type(right) in (int, float)
    if symbol in ORDERING:
        if numbers or (type(left) is type(right) and isinstance(left, (str, datetime))):
            return ORDERING[symbol](left, right)
        raise Mini1CError(f"Несовместимые типы для сравнения {symbol!r}")
    if symbol == "+" and isinstance(left, str) and isinstance(right, str):
        return left + right
    if not numbers:
        raise Mini1CError(f"Операция {symbol!r} требует числовые операнды")
    if symbol == "/" and right == 0:
        raise Mini1CError("Деление на ноль")
    return ARITHMETIC[symbol](left, right)


def require_array(value):
    if not isinstance(value, Array):
        raise Mini1CError("Операция требует значение типа Массив")
    return value


def condition(value, keyword):
    if not isinstance(value, bool):
        raise Mini1CError(f"Условие {keyword} должно быть логическим")
    return value


def loop_bound(value):
    if type(value) not in (int, float) or (type(value) is float and not math.isfinite(value)):
        raise Mini1CError("Граница цикла Для должна быть конечным числом")
    return value


def checked_arguments(name, values, arity, evaluate):
    if len(values) != arity:
        raise Mini1CError(f"{name}: ожидается аргументов {arity}, получено {len(values)}")
    return [evaluate(value) for value in values]


def run_scope(env, ast, routines=None, in_function=False):
    try:
        return interpret(env, ast, routines, in_function)
    except LoopBreak:
        raise Mini1CError("Прервать допустимо только внутри цикла") from None
    except LoopContinue:
        raise Mini1CError("Продолжить допустимо только внутри цикла") from None


def interpret(env, ast, routines=None, in_function=False):
    if routines is None:
        routines = {}

    def evaluate(node):
        return interpret(env, node, routines, in_function)

    def run_body(statements):
        for statement in statements:
            evaluate(statement)

    def loop_iteration(statements):
        try:
            run_body(statements)
        except LoopBreak:
            return False
        except LoopContinue:
            pass
        return True

    spec, *args = ast
    if spec == "block":
        declarations, statements = args
        run_body(declarations)
        run_body(statements)
    elif spec in ("proc", "func"):
        name, params, body = args
        key = name_key(name)
        if key in routines or key in SYSTEM_FUNCTIONS:
            raise Mini1CError(f"Имя {name!r} уже занято")
        keys = [name_key(param) for param in params]
        if len(set(keys)) != len(keys):
            raise Mini1CError(f"{name!r}: повторяющиеся параметры")
        routines[key] = (spec, keys, body)
    elif spec == "assign":
        name, value = args
        env[name_key(name)] = evaluate(value)
    elif spec == "call":
        name, values = args
        key = name_key(name)
        if key in SYSTEM_FUNCTIONS:
            arity, implementation = SYSTEM_FUNCTIONS[key]
            return implementation(*checked_arguments(name, values, arity, evaluate))
        if key not in routines:
            raise Mini1CError(f"Неизвестная функция или процедура {name!r}")
        kind, params, body = routines[key]
        arguments = checked_arguments(name, values, len(params), evaluate)
        # У процедур оставляем лекционную копию окружения.
        local = env.copy() if kind == "proc" else {}
        local.update(zip(params, arguments))
        try:
            run_scope(local, body, routines.copy(), kind == "func")
        except FunctionReturn as result:
            return result.value
    elif spec == "return":
        if not in_function:
            raise Mini1CError("Возврат значения допустим только внутри функции")
        raise FunctionReturn(evaluate(args[0]))
    elif spec == "var":
        name = args[0]
        key = name_key(name)
        if key not in env:
            raise Mini1CError(f"Переменная {name!r} не определена")
        return env[key]
    elif spec in ("number", "str"):
        return args[0]
    elif spec == "binary":
        symbol, left, right = args
        return binary(symbol, evaluate(left), evaluate(right))
    elif spec == "negate":
        value = evaluate(args[0])
        if type(value) not in (int, float):
            raise Mini1CError("Унарный минус требует число")
        return -value
    elif spec == "if":
        branches, else_body = args
        for test, body in branches:
            if condition(evaluate(test), "Если или ИначеЕсли"):
                run_body(body)
                return
        run_body(else_body)
    elif spec == "for":
        name, start_expr, stop_expr, body = args
        key = name_key(name)
        current = loop_bound(evaluate(start_expr))
        stop = loop_bound(evaluate(stop_expr))
        env[key] = current
        while current <= stop:
            env[key] = current
            if not loop_iteration(body) or current == stop:
                break
            next_value = current + 1
            if next_value == current:
                raise Mini1CError("Счётчик цикла Для слишком велик для шага 1")
            current = next_value
    elif spec == "while":
        test, body = args
        while condition(evaluate(test), "Пока"):
            if not loop_iteration(body):
                break
    elif spec == "foreach":
        name, collection, body = args
        key = name_key(name)
        array = require_array(evaluate(collection))
        for value in tuple(array.items):
            env[key] = value
            if not loop_iteration(body):
                break
    elif spec == "break":
        raise LoopBreak()
    elif spec == "continue":
        raise LoopContinue()
    elif spec == "new_array":
        sizes = args[0]
        if len(sizes) > 1:
            raise Mini1CError("Новый Массив принимает не более одного размера")
        size = nonnegative_integer(evaluate(sizes[0]), "Размер массива") if sizes else 0
        return Array(size)
    elif spec == "index":
        receiver, index = args
        return require_array(evaluate(receiver)).get(evaluate(index))
    elif spec == "index_assign":
        target, value = args
        _, receiver, index = target
        array = require_array(evaluate(receiver))
        position = evaluate(index)
        array.set(position, evaluate(value))
    elif spec == "method":
        receiver, name, values = args
        array = require_array(evaluate(receiver))
        entry = ARRAY_METHODS.get(name_key(name))
        if entry is None:
            raise Mini1CError(f"Неизвестный метод массива {name!r}")
        arity, method = entry
        return method(array, *checked_arguments(name, values, arity, evaluate))
    else:
        raise TypeError(f"Неизвестный узел AST: {spec!r}")
    return None


def main():
    cli = argparse.ArgumentParser(description="Интерпретатор Мини-1С на базе лекционного исходника")
    cli.add_argument("file", type=Path, help="Скрипт Мини-1С в UTF-8")
    options = cli.parse_args()
    try:
        code = options.file.read_text(encoding="utf-8").removeprefix("\ufeff")
        tokens = Mini1CLexer().tokenize(code)
        tree = Mini1CParser().parse(tokens)
        run_scope({}, tree)
    except RecursionError:
        print("Ошибка: превышена допустимая глубина вызовов", file=sys.stderr)
        return 1
    except MemoryError:
        print("Ошибка: недостаточно памяти", file=sys.stderr)
        return 1
    except (OSError, UnicodeError, Mini1CError, ValueError, OverflowError) as error:
        print(f"Ошибка: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
