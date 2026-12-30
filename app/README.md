# babb-pi (individual)
`./babb-pi status|fold|verify|devices`, `money in|out AMOUNT --pair X`, `count UNIT N`, `task TEXT`, `note TEXT`, `serve --port 8766` then http://127.0.0.1:8766
Data `~/.babb-pi/marks.jsonl` hash-chained JSONL. Python stdlib only.

## Browser UI
`serve` opens a full local UI mirroring and extending the CLI: GOT/PAID
circles and fold totals (owe, pending `?`, counts), money/count/task/note
forms, tasks & notes, newest marks, devices, and a LOG OK/BROKEN verify
badge. One API under both faces:

- `GET /api/status|fold|verify|devices`, `GET /api/marks?limit=N`
- `POST /api/money {dir,amount,pair}`, `/api/count {unit,n}`,
  `/api/task {text}`, `/api/note {text}` → 201 sealed mark, or 400 refusal

Writes append through the same store as the CLI; nothing is edited.
Localhost only.
