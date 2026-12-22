# Design review checklist

Every item is a check that a reviewer can answer from the requirements file, the diagrams or the output of
the design programs.

## Requirements

- [ ] Every requirement has an id, a value with a unit, a way to verify it and the design element that meets it.
- [ ] tools/trace.py lists every requirement without a test, and the list is in the review notes.

## Behaviour

- [ ] The day, the bad day and the very bad day are drawn, and each arrow is a message in the tables.
- [ ] Every uncommon operation (maintenance, update, recovery) has a state, an exit and a time limit.
- [ ] Every state machine matrix has no gap, and every cell that cannot happen has a reason.
- [ ] tools/cells.py lists the handled cells that no scenario reaches, and each has a test planned.

## Timing and hardware

- [ ] Every buffer between hardware and a task is sized from the longest stall, with the margin printed.
- [ ] Every task has a priority, a period, a work time and a response time from tools/rta.py.
- [ ] Every peripheral has one task that drives it.

## Memory

- [ ] design/budget.csv lists every component, and tools/budget.py reports the total inside the margin.
- [ ] Every block of memory has one owner at any time, and the model that checks it passes.

## Decisions

- [ ] Each decision that is costly to reverse has an ADR with the numbers that led to it.
