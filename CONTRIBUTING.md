# Contributing

Thanks for taking an interest in **FR3-RE**! Any help is genuinely welcome, whether you're resolving a single stubborn function or finishing off an entire object file.

To keep reviews manageable and the codebase clean, there are just a few things to keep in mind before opening a pull request:

* **Go for quality over quantity.** Submitting 1 or 2 completely `matching` files—or wrapping up specific `nonmatching` / `todo` functions—is way more helpful than dumping 10+ half-finished files into a single PR. Massive, incomplete PRs are a pain to review and will likely be closed.
* **AI / agentic help is totally fine, just sanity-check it.** If you're using AI tools (preferably strong reasoning models like **Claude Opus** or **Codex**), make sure you actually read through the generated C code before opening a PR. Don't submit hallucinated logic, complete nonsense, or code that doesn't actually pass `tools/match.py`. Also, point your agent at [`CLAUDE.md`](CLAUDE.md) and [`docs/nonmatching.md`](docs/nonmatching.md) first so it doesn't waste time repeating things we've already ruled out.
* **Keep CRLF line endings.** Watcom 11.0c miscounts `#line` on LF files and breaks `__LINE__` values, so make sure any `.c`/`.h` files you touch stay CRLF.
* **Run the matcher before pushing.** Check your file with `python tools/match.py <file> -v` and run `python tools/match.py` to update `docs/functions.csv` and make sure nothing else broke.
* **Don't stage game files.** Double-check that `fr3.exe`, `3rdparty/`, or anything from `Versions/` isn't accidentally committed.

Thanks again for helping out!

— **bulva2** (Yes, I will check the PRs myself, they won't be automated by AI)
