# Birthday roasts — short design

Issue #20. Asked by David, 2026-12-06. This repo is public, so the two people this is for are
called "the 21-year-old" and "the 26-year-old" here. Their names live only on the Pi.

## Why

Two family birthdays are coming up: a 21st and a 26th. On those days David wants the sign to
roast the birthday people all day long, with the football scores every third screen instead
of every other one.

## Goals

- On a birthday, the birthday show roasts each birthday person all day, taking turns between
  them when several share the day.
- Two kinds of roasts:
  - **General roasts** live in the repo with no names. There are roasts for any age and a set
    for each particular age, 21 and 26 to start. `{NAME}` and `{AGE}` are filled in on the
    sign from the Birthdays list on the phone page.
  - **Personal roasts** David tells Claude. They live only on the Pi, never in the repo.
- On a birthday, the football scores come up after every third screen, roast or anything
  else, instead of after every screen.

## Non-goals

- No way to add personal roasts from the phone page. David chose "Tell Claude": he tells
  Claude, and Claude puts them on the Pi.
- Other shows keep scores after every screen.
- No sets for ages other than 21 and 26 yet. Adding one later means editing the words file.

## Anti-goals

- Real names or personal details in the public repo: code, tests, samples, docs, issues or
  commit messages.
- Mean roasts. They stay good-natured, nothing the neighbors would mind reading in the window.
- Gendered wording in the general roasts. They use the name and "YOU", never "HE" or "SHE".

## Approaches considered

| Approach | Trade-off |
|---|---|
| Phone page Roasts box | Anyone can add a roast on the day, but it's the most building. Not chosen. |
| **Tell Claude** (chosen by David) | Claude writes the roasts into a file on the Pi. Least building; every change goes through Claude. |
| Phone messages | Nothing to build, but each shows once and isn't tied to a person or day. Not chosen. |

## How it works

- **Today file.** It gains `people`: each birthday person's name and age, with the age empty
  when no birth year was given. It's written by `pi/scores.py` alongside `names` and
  `turning`.
- **Personal roasts file.** `/var/lib/led-sign/roasts` on the Pi holds one roast per line,
  as `NAME: ROAST`. The Pi sign program reads it and re-reads it when it changes.
  `pi/deploy.sh` backs it up to `~/.led-sign/roasts` and puts it back if it's missing, just
  like the birthdays. The preview gets a sample file with made-up names.
- **The pass on a birthday.**
  - It runs HAPPY BIRTHDAY, then the names, then the "TURNS 21!" text.
  - Then roast, roast, cake, roast, roast, interlude, roast, roast, interlude, roast, roast,
    finale.
  - Each roast scrolls with the parade behind it, like the jokes do now.
  - If nobody has a birthday today (the show was picked by hand), the joke slots play the
    present jokes, as now.
- **Order** (my call).
  - Roasts take turns between the birthday people.
  - Each person's personal roasts come up every other time it's their turn, and their
    general roasts fill the rest. Their own age's set and the any-age set are mixed, with no
    repeats until all have shown.
  - Roasts that use `{AGE}` are skipped for someone without a birth year.
- **Scores.**
  - The birthday show counts screens and shows the scores after every third.
  - The count carries over from one pass to the next.
  - A phone message counts as a screen. It takes one roast slot in three while it's set.
  - On days with no games, nothing is shown in its place, as now.

## Left to the builder

- The exact format of the `people` value and the field sizes.
- How the roast text is put together in memory. The birthday show is Pi-only, so RAM is fine.
- The general roast lines themselves: about 12 for any age, and 10 each for 21 and 26.

## Done when

- The birthday show roasts each birthday person all day, with general and personal roasts,
  and scores every third screen.
- Tests cover the order, the `{NAME}`/`{AGE}` fill-in, the every-third scores and the
  today-file `people` value.
- The README explains the roasts.
- It's on the Pi, with David's personal roasts in place, before the birthdays.
