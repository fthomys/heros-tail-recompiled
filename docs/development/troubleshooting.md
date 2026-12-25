# When it stops

Read the log from the start to the first oddity. Later ones are often its consequences.

| The log says | Meaning | What to do |
|---|---|---|
| `[ICALL] Failed to resolve VA` | a call to code the analysis did not find | `tools/run.py <version> --seeds` adds it to `config/<version>.seeds.json`, then `make` |
| `start routine ... not found in dispatch` | the same for a thread | the same |
| `[ICALL] target ... is not code` | a null or broken function pointer | find who should have set it: `RECOMP_WATCH=<address>` |
| `[UNIMPL]` | an instruction without translation was reached | check that it is code at all |
| `[CRASH]` | a bad memory access, with guest function and call chain | look the function up in `gen/<version>/analysis/disasm/asm/` |
| `[GPU] ... is not supported` | the renderer does not know something | build it, compare with `--software` |
| `the game library has no hook at` | `runtime/manual_<version>.c` has a hook the library was made without | `make` |
| nothing more | the game waits for something | `tools/run.py <version> --threads 10` shows where every thread stands |

An address belongs into a seed file only if a run called it or the
disassembly shows a function there. Data seeded as code cuts real
functions apart.

A stub that only ends a wait hides the fault: find out what the game waits for. The Xbox has
one processor, here the threads really run at the same time, so what the game or
DirectSound protects only by raising the IRQL is not protected.
