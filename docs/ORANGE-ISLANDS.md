# Orange Islands campaign

An optional native Gym Leader Castle campaign. Choose Orange Islands in the Workshop launcher, then enter White City → Gym Leader Castle. The original map geometry, team entry, three-on-three battle engine, and result screens are retained. Five unlocked Castle nodes instead contain new themed one-battle encounters:

- Mikan Island — Cissy (Coral-Eye Badge), Water precision team
- Navel Island — Danny (Sea Ruby Badge), rugged endurance team
- Trovita Island — Rudy (Spike Shell Badge), mixed-type matchup team
- Kumquat Island — Luana (Jade Star Badge), Psychic/Ground teamwork team
- Pummelo Island — Drake, six-member champion roster inspired by his anime battle

These are Gen 2 Stadium battles (not the anime's special competition rule sets or double battles). Portraits are original low-resolution illustrations composited into the native trainer picture frame from the user's own ROM; no official portrait screenshots or game data bundled. Original map geometry is intentionally retained in this first implementation.

Actual native wins unlock the next island and save an independent `.orange` record next to the selected Stadium save, with replay possible for any unlocked island. Defeats never erase earned badges. Launching normally restores the original Castle without altering its progress. Orange does not consume or create the original Stadium suspend record; exit between battles and reenter the same campaign to resume. A malformed campaign record is rejected rather than overwritten automatically. Keep the app installed over the old version; do not clear app data. Backups of campaign records are not yet guaranteed unless separately verified.

The source-level test validates five-stage unlock, resume, isolation and native roster/text/portrait frame construction without a ROM. Physical Retroid gameplay, actual scene transitions, and portrait appearance with the real native renderer still need to be tested.
