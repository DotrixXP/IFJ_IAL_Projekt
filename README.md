# IFJ_IAL_Projekt

Autoři:
Ondřej Absolon xabsolo00
Michal Knop xknopmi00
Dominik Pazdera xpazded00
Matěj Staníček xstanim00

Testy spustíte příkazem `make test`.

`make coverage` vytvoří samostatný build pomocí GCC a gcov, spustí testy
a vyžaduje 100% pokrytí vykonatelných řádků. Měří `function_list.c`, `scanner.c`, `stack.c`,
`dynamic_string.c` a `utils.c`; stejně jako unit testy vynechává vstupní
bod `src/main.c`. Vypisuje také pokrytí výsledků větvení.
Detailní reporty `.gcov` a výstup testů najdete v `bin/coverage/`.

Testy používají linkerové obaly funkcí `malloc`, `realloc` a `string_append`
pro řízené selhání závislostí. Při měření pokrytí ukládají počítadla také
z potomků vytvořených přes `fork`. Běžný build tyto obaly nepoužívá.
Obal `free` umožňuje spolu s obaly alokací kontrolovat úniky paměti
při inicializaci a rušení seznamu funkcí.
