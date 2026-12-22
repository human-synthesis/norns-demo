# norns-demo — agent guide

Demo and reference app for Norns: the notes feature (Cloudflare D1 + form actions + DI + valibot + TRON endpoint) and tic-tac-toe (components + stores), each written once in Norns (`src/routes/examples/norns/`, `src/lib/norns/`) and once in vanilla SvelteKit (`src/routes/examples/svelte/`, `src/lib/svelte/`) for comparison, plus the norns-ui showcase at `src/routes/examples/ui/+page.n` (every component with live props — the best place to see how a component is used).

## Layout

```
src/
  hooks.server.c                     boots the runtime with the TRON serializer
  lib/norns/notes/server/module.c    binds `db` to event.platform.env.DB (D1) per request
  routes/examples/norns/notes/       +page.n / +page.server.c, [id]/, notes.css
  routes/examples/norns/tic-tac-toe/ Game.n, Board.n, Cell.n, store.c, ai.c
  routes/examples/svelte/            the vanilla twins (.svelte / .ts) — do not "convert" them
  routes/examples/ui/+page.n         norns-ui showcase
  routes/api/notes/+server.c         paged list (listQuery + schema-mode TRON) and create
  routes/api/notes/{search,stats,export,seed}/+server.c  picker options, columnar stats (cached), agent-facing export (cached), demo seeding
  routes/examples/tron/              the five TRON payload examples: table, picker, stats, form, agent
  lib/norns/notes/client/api.c       browser API client (createApi with the noteWire contract) + typed helpers
  lib/norns/notes/                   server/{module,repo,service,public}.c + shared/schema.c
  lib/svelte/notes/                  vanilla data layer
migrations/notes/*.sql               applied with `bun run db:migrate` (local D1 under .wrangler/state/) — not `norns migrate up`
wrangler.toml                        Worker + D1 binding `DB`; deploy by hand with `bun run deploy`
```

Import project code explicitly (`import { notes } from '$lib/norns/notes/server/public'`, `import { play } from './store'`); only framework helpers and components are auto-imported. The vanilla side is covered by `bun run check:svelte`; the Norns side by `bun run lint`, `bun run check` and `bun run build`.

## Commands

```sh
bun run dev              # http://localhost:5173
bun run db:migrate       # apply migrations to the local D1 (first run); db:migrate:remote for production
bun run lint             # norns lint — Civet / Pug pitfall scan (templates + script blocks)
bun run check            # norns check — preprocess + compile every .n / .c / .svelte
bun run check:svelte     # svelte-check over the vanilla .svelte / .ts side only
bun run build            # full Vite build
bunx norns diag <file>            # JS that Civet emits for a .c / .n script
bunx norns diag --template <f.n>  # Svelte source the compiler sees after Pug / Civet / auto-import
```

## Only here

- **The notes feature needs a D1 binding** (the adapter's platform proxy supplies it in dev), so it has no unit test; exercise it through `bun run db:migrate` + the dev server. Deploys are user-gated.
- **`route({ cache })` hits only show on a deployed Worker.** The dev proxy's Cache API is a no-op, so `x-norns-cache` is always `miss` locally; `ETag` / 304 works everywhere.
- **Braces in Pug text are Svelte expressions.** Write prose without literal `{ }` or use `{'{'}`.

## Working with norns (Civet + Pug + Svelte 5)

`.c` is Civet, `.n` is a Pug template plus a Civet `<script>`. **When Civet does not parse something, write that file in `.js`**; do not fight the parser.

**Look things up instead of reading files:**

```sh
bunx norns map [feature]     # what each feature offers, every route and who may use it
bunx norns ui [Component]    # props and an example
bunx norns diag <file>       # the JS Civet makes of it; --template for the Svelte markup of a .n
bunx norns review [commit]   # permissions, routes, SQL and public functions this change touches
bunx norns new resource|route|feature …   # writes the files in the right shape; `--help` lists the options
bunx norns security          # policy breaches, risky changes, vulnerable dependencies
bunx norns verify            # lint, check, tests, build, security; prints only what fails; --changed is the fast round
```

**Syntax.** `x := 1` is const, `x .= 1` is let: `$state` you reassign needs `.=`. In Pug: `attr!="{expr}"`, text `{expr}`, `+if('a')` / `+elseif('b')` / `+else`, `+each('rows as row (row.id)')`, `+snippet('name', arg)`, `| {@render name(x)}`, `| {@html x}`. One element per line; a parse error shows on the line after the mistake. `norns lint` explains the other known traps when you hit one.

**What no tool tells you:**

- `raw: any` alone on a line is not a declaration: write `raw .= null` or `let raw: any = null`.
- `x = y if (a)[k]` calls `y`; name the condition first.
- A layout `load` does not protect form actions: SvelteKit runs `?/action` first. Use `can:` on the action or route.
- `page.actions` handlers get `{ input, container, event, user }`; route parameters are in `event.params`.
- `+page.server.c` actions take `formData`; JSON from `fetch` goes to a `+server.c` route.
- norns-ui `Tabs` renders only the active panel: fields on the others are not submitted. For a form, toggle `hidden` on your own panels.
- Bindings and secrets on Cloudflare: `import { env } from 'cloudflare:workers'`. Anything that resolves `db` is bound with `app.bind`, never `single`.
- There is no `svelte.config.js`: options go flat into `sveltekit(nornsConfig({ … }))` in `vite.config.js`. Never set `server.allowedHosts: true`: name the proxy's hosts in `NORNS_ALLOWED_HOSTS` (`.env.local`).
- **Who may use it is part of the definition.** With `boot({ strict: true })` every `route()`, `page.load` and action needs `can: '…'` or `public: true`, or it answers 500 and `norns lint` fails. `public: true` is a decision: do not add it to silence the rule. Rows that belong to a user: `resource(…, { owner: 'user_id' })`, opened with `notes(container, user.id)`.
- A place that breaks a rule on purpose says why, on the line above: `// norns-allow <rule>: reason` (`//-` in Pug).
- Sign-in, sign-up and other forms open to everyone take `limit: { max: 5, per: 60 }`. A failed form gets back `values` without passwords, tokens and files.
- `svelte-check` does not read `.n` or `.c`; `norns check` does.
- No ORM in apps, Drizzle included: hand-written SQL in `repo.c`, or `resource()`. Why: `resource()` already covers CRUD; SQL stays in one place; the schema has one source, the SQL files `norns migrate` runs; and `and` / `or` / `not` are Civet operators, so `import { and } from 'drizzle-orm'` does not parse. The `norns` drivers still support Drizzle for other projects.
- No `bcrypt` / `argon2` / `Bun.password` (`node:crypto` scrypt).
- `podman-compose restart` keeps old environment variables: `up -d --force-recreate <service>`.

**Done means:** `norns verify` passes, and you requested the changed route through `bun run dev` with `curl`, POST actions included (`-H 'Origin: http://localhost:5173' -H 'Accept: text/html'`).
