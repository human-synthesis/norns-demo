import { tronSerializer } from '@human-synthesis/norns-tron/server'

// Vite's import.meta.glob picks up every feature's module file at build time
// and eager-loads them so boot() can register their bindings up front.
features := import.meta.glob './lib/norns/*/server/module.c', { eager: true }

// serializer: TRON wire format for route() responses, content-negotiated —
// clients sending `Accept: application/tron` get TRON, everyone else gets
// plain JSON. Delete the line to serve JSON only.
//
// strict: every route, load and action says who may use it (`can:` or
// `public: true`), and responses get security headers and a body limit.
//
// Not `await boot`: a top-level await here leaves the built Cloudflare Worker
// unable to start ("Top-level await in module is unsettled"), so each hook
// waits instead.
booting := boot { features, strict: true, serializer: tronSerializer() }

export handle := (input) =>
	app := await booting
	app.handle input

export handleError := (input) =>
	app := await booting
	app.handleError input
