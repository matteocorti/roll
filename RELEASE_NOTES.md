## Unreleased

Source builds no longer require `pkg.m4` to generate a working
`configure` script. This addresses the failure reported on FreeBSD
in [#14](https://github.com/matteocorti/roll/issues/14). Without
`pkg-config`, configuration warns and skips Bash completion by default.
Use `--with-bash-completion-dir=PATH` to install it in a specific
directory or `--without-bash-completion-dir` to disable it explicitly.

Use `roll '10+-d6'` or `roll '10±d6'` to add even rolls to 10 and
subtract odd rolls. With `roll '+-d6!'`, only consecutive repeats of
an initial 5 or 6 count. For example, 5, 5, 6 gives -10. The rule
generalizes to the highest even and odd faces of any die with at
least two sides. Ordinary `d6!` still adds the final roll.

Use `roll '3d6>1<6'` to reroll both ones and sixes, or
`roll '4d6>1k3+2'` to reroll ones, keep the highest three and add 2.
Filters apply together to each die. Keep and drop operations run from
left to right. Both `8d6-H-H-L-L` and `8d6HXHXLXLX` sum the middle four.
Impossible filters and invalid selections report an error.

Use `roll 'd6!'` to roll again on every maximum and add the results.
Rolling 6, 6 and 4 gives 16. Each die explodes independently, so
`roll '4d6!h3'` keeps the three highest totals after all extra rolls.
The `!=` reroll filter keeps its existing meaning.

Roll Blood Bowl block dice with `roll db`, `roll 2db` or `roll 3db`.
With multiple dice, the attacker chooses by default. For a defender's
choice, use `roll 2db against` or `roll -- -2db`. Both forms also work
with three dice. The command displays every face and leaves the choice
to the player. Block rolls are standalone expressions.

## 2.8.0

`D66` now rolls two six-sided dice. The first gives the tens digit and the second gives the units digit. For example, rolling 3 followed by 6 gives 36.

If you used `D66` for a single 66-sided die, switch to lowercase `d66` to keep that behavior.
