// The icons this app names, so that no visitor's browser has to ask
// api.iconify.design for them. After using a new `lucide:` icon run
// `bun run icons`; one that is missing shows an empty box.
import { addCollection } from '@iconify/svelte';
import icons from './icons.json';

addCollection(icons);
