# roll

roll is a program to roll dices specified in a simple and intuitive way.

![](https://img.shields.io/github/v/release/matteocorti/roll)&nbsp;![](https://img.shields.io/github/downloads/matteocorti/roll/latest/total)&nbsp;![](https://img.shields.io/github/downloads/matteocorti/roll/total)&nbsp;![](https://img.shields.io/github/license/matteocorti/roll)&nbsp;![](https://img.shields.io/github/stars/matteocorti/roll)&nbsp;![](https://img.shields.io/github/forks/matteocorti/roll)

## Building from source

From a Git checkout, run `./regen.sh`, then `./configure` and `make`.
Release archives already include `configure`. See [INSTALL](INSTALL) for
installation instructions.

Bash completion is optional. Generating `configure` does not require
`pkg.m4`. By default, `configure` uses `pkg-config` to find the completion
directory for `bash-completion` 2.0 or newer. If the lookup fails, the
script goes under `bash-completion/completions` in the configured data
directory. If `pkg-config` itself is missing, configuration warns and
skips completion. You can override detection with either option:

- `./configure --with-bash-completion-dir=PATH` installs the script in
  the specified directory when you run `make install`.
- `./configure --without-bash-completion-dir` disables completion.

## Synopsis

```
roll [-hpsv] [--version] [--] expression
```

## Description

Rolls a user-defined dice sequence. The dices to roll are defined using `dN` where `N` is the number of sides. Dices can be rolled multiple times by prepending the number of repetitions (e.g., `3d6`) and used in simple mathematical expressions (e.g., `2d8+4`).

## Options

```
--help, -h
       help

--positive, -p
       allow only positive results

--sum-series, -s
       show the sum of roll series

--verbose, -v
       verbose (displays the result for each roll)

--version
       prints the version of the program
```

## Expressions

Expressions are in dice notation (also known as dice algebra, common dice notation or RPG dice notation).

Die rolls are expressed in the form `NdX` or `NDX` where `N` is the number of dices (`1` if omitted) and `X` the number of dice faces.

roll also accepts `W` (German) or `T` (Swedish) to specify a dice (`D` in English)

If the final number is omitted, it is assumed to be a six.

To this basic notation, an additive modifier can be appended, yielding expressions of the form, `NdX+C`. The plus can be replaced by a minus sign ("`-`") for subtraction. `C` is a number to be added subtracted from the final total.

See: [http://en.wikipedia.org/wiki/Dice_notation](http://en.wikipedia.org/wiki/Dice_notation)

### Percentile dice (`d%`)

Often, the variable `X` in the above notation will be "`%`". Although a 100-sided die does exist, it is both more common and more uniformly random to use a combination of two ten-sided dice known as percentile dice, where one die  represents tens and the other units.  A roll of two zeroes means 100.

If you want to roll a single 100-sided die use the "`d100`" notation.

### d10x

d10x is equivalent to d10 x d10 and gives a non-linear distribution.

### Blood Bowl block dice (`db`)

Roll one block die with `db` or `1db`. Each die has six faces. Push appears
twice, and Attacker Down, Both Down, Defender Stumbles and Defender Down
each appear once.

With two or three dice, roll prints every face and tells you who chooses.
The player makes the choice.

| Who chooses | Two dice | Three dice |
| --- | --- | --- |
| Attacker | `2db` or `2db for` | `3db` or `3db for` |
| Defender | `2db against` or `-2db` | `3db against` or `-3db` |

Use `--` before a negative count to end option parsing. For example,

```console
$ roll 2db
Push, Defender Down (attacker chooses)
$ roll -- -2db
Attacker Down, Push (defender chooses)
```

Block dice must stand alone. They cannot be combined with arithmetic,
filters, keep or drop modifiers, repetitions or comma-separated rolls.

### D66

`D66` rolls two six-sided dice. The first gives the tens digit and the second
gives the units digit. For example, a 2 followed by a 5 gives 25.
Lowercase `d66` rolls one 66-sided die.

### Fudge dice (`dF` or `df`)

The Fudge role-playing game system uses customized "Fudge dice" which have an equal number of plus, minus and blank sides.

### Multipliers

In some games, the above notation is expanded to allow for a multiplier, as in `NdXxC` or `CxNdX`, where "`x`" or "`*`" denotes multiplication (can be replaced by "`/`" for division) and `C` is a natural number.

Results are rounded up.

### Even-odd dice (+-dN or ±dN)

Use `roll '+-d6'` or `roll '±d6'` to add even faces and subtract odd
faces. For example, `roll '10+-d6'` gives 14 on a 4 and 7 on a 3.
The number before the sign is a base value. To make three separate
rolls, use `roll '3{+-d6}'`.

With `+-d6!`, an initial 6 or 5 starts a chain. Roll again as long as
the same face appears. Count each matching face with its original sign
and discard the first different face, even if it is the other extreme.

* 6, 6, 4 gives 12.
* 5, 5, 5, 6 gives -15.
* 6, 5 gives 6. An initial 4 gives 4 without a reroll.

For `+-dN!`, the triggers are the highest even and highest odd faces.
For example, `±d5!` triggers on 4 and 5. Use at least two sides with
`!`. Quote the expression to protect `!` from the shell. Use
`roll -v '+-d6!'` to see every roll, including the discarded face.

### Exploding dice (!)

Append `!` to a die to roll it again whenever it shows its maximum.
Add every roll, including the last one. For example, if `d6!` rolls
6, 6 and 4, the result is 16.

Each die explodes independently. With `3d6!+4`, add 4 once after all
three dice finish. With `4d6!h3`, keep the three highest accumulated
totals. If the four dice give 6 followed by 2, then 5, 4 and 1, the
result is 8 + 5 + 4 = 17.

Use single quotes in the shell to protect the exclamation mark, as in
`roll '4d6!h3'`. Use `roll -v 'd6!'` to see each roll.

Ordinary dice need at least two sides. The maximum for `d%!` is 100
and for `D66!` it is 66. Fudge and block dice cannot explode.
Use either an explosion or a reroll filter on a die. For example,
`d6!=2` still rerolls a 2. In test mode, a fixed roll that would
explode forever (such as `d3!`) produces an error.

### Reroll filters

Put filters immediately after the die. Each die is rerolled until the
same result passes every filter. Use `>`, `>=`, `<`, `<=`, `!=` or `<>`.
For example, `3d6>1<6` rerolls both ones and sixes. Adding `!=4` leaves
only 2, 3 and 5. A filter that rules out every face produces an error.
Quote expressions in the shell to protect comparison signs.

### Keep and drop

After filtering, apply modifiers from left to right. Each modifier acts
on the dice still in play. Sum the remaining dice before applying arithmetic.

* `hN` or `kN` keeps the highest N dice. `lN` keeps the lowest N.
* `HX` or `-H` drops one highest die. `LX` or `-L` drops one lowest die.
* You cannot keep more dice than remain or drop the last die.

For example, `roll '4d6>1k3+2'` rerolls ones, keeps the highest three
dice and adds 2. With rolls of 1, 3, 5 and 6, `4d6k3l2` keeps 3, 5
and 6 first, then 3 and 5, for a total of 8.

Use `roll '8d6-H-H-L-L'` or `roll '8d6HXHXLXLX'` to sum the middle
four of eight dice. Exploding dice also support chained selections,
but a die cannot have both `!` and reroll filters.

### Series and repetitions

It is possible to concatenate top-level expressions with a comma ("`expression, expression`") and to repeat the execution of an expression or a set of expressions by using a counter and curly brackets ("`N{ expression}`")

### Examples

```
3d6        rolls 3 6-sided dices and sums the results
           (can be abbreviated with "3d")
1d8 + 3    rolls 1 8-sided die and adds 3
                  (can be abbreviated by "d8+3")
d%         rolls 2 10-sided dices: one represents the tens and
           the other units
1d6x5      rolls 1 6-sided dice and multiplies the result by 5
1d6 / 2    rolls 1 6-sided dice and divides the result by 2 (1d3)
4d6h3      rolls 4 6-sided dices and keeps the 3 highest results
           (discarding the lowest)
4d6LX      rolls 4 6-sided dices and discards the lowest
"6{3d6}"   rolls 3d6 6 times (expression
           is quoted to avoid the { and { being interpreted
           by the shell)
"1d6>2"    rolls 1d6 until the result is bigger than 2 (expression
           is quoted to avoid the > being interpreted as
           redirection by the shell)
4DF        rolls 4 Fudge dices
```



### Grammar (EBNF)

```
expression   := term { "+" term | "-" term | signedTerm } .
signedTerm   := signedDie [ ("*"|"x"|"/") number ] .
signedDie    := ("+-"|"±") ("d"|"D"|"w"|"W"|"t"|"T") number [ "!" ] .
term         := number | factor [ ("*"|"x"|"/") number |
                number ("*"|"/") factor | "(" expression ")" .
factor       := number | signedDie | FilteredDice | number FilteredDice { selection } .
selection    := ("h"|"H"|"k"|"K"|"l"|"L") number | ("h"|"H"|"k"|"K"|"l"|"L") "X" | "-H" | "-L" | "-h" | "-l" .
FilteredDice := dice "!" | dice { filter } .
filter       := (">"|">="|"<"|"<="|"!="|"<>") number .
dice         := "d" | "D" | "w" | "W" | "t" | "T" [ number | "%" | "F" | "f" | "X" ]
```

## Publishing a release

Update the version in `configure.ac` and `Makefile.am`, review `NEWS.md`,
`ChangeLog` and `RELEASE_NOTES.md`, and commit the release changes.
The full contents of `RELEASE_NOTES.md` become the GitHub release notes.

Run `./utils/publish.sh --dry-run` to build the current commit in a temporary
directory, check the version, manual date and copyright years, run the
tests and create `roll-VERSION.tar.gz` in the repository root. This
works offline and excludes uncommitted changes.

Push the release commit to GitHub, then run `./utils/publish.sh` with an
authenticated GitHub CLI (`gh`). Review the notes and confirm to publish
the archive as `vVERSION`. The script fetches the new tag without
merging changes. Publishing triggers the RPM workflow.
