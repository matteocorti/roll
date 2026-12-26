## Unreleased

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
