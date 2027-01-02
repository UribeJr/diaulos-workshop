# Orange Islands campaign

An optional native Gym Leader Castle campaign. Choose Orange Islands in the Workshop launcher, then enter White City → Gym Leader Castle. The original team entry, three-on-three battle engine and result screens are retained, but the Castle navigation screen is completely replaced by an Orange archipelago map with five sequentially unlocked island challenges (13 battles total):

- Mikan Island — Fisher Kai, Sailor Reed, then Cissy (Coral-Eye Badge), Water precision team
- Navel Island — Skier Skye, Black Belt Taro, then Danny (Sea Ruby Badge), rugged endurance team
- Trovita Island — Firebreather Ember, Guitarist Amp, then Rudy (Spike Shell Badge), mixed-type matchup team
- Kumquat Island — Medium Mira, Sage Ren, then Luana (Jade Star Badge), Psychic/Ground teamwork team
- Pummelo Island — Drake, six-member champion roster inspired by his anime battle

These are Gen 2 Stadium battles (not the anime's special competition rule sets or double battles). Leader portraits are low-resolution anime character crops, composited into the native trainer frame from the user's own ROM. The eight preliminary trainers use the original ROM's trainer-class portraits, without any additional artwork. The native Castle opponent board displays the three-trainer sequence. See [artwork provenance](ORANGE-ASSETS.md). A custom, original archipelago scene replaces the stock Castle navigation; native battle stages are reused. No ROM is bundled.

Only an actual native gym leader or champion win following all preceding required victories unlocks the next island and saves an independent `.orange` record next to the selected Stadium save, with replay possible for any unlocked island. Defeats never erase earned badges. Launching normally restores the original Castle without altering its progress. Orange does not consume or create the original Stadium suspend record; finish the boss to save the badge. An exit, loss followed by retry, or cancellation before the boss restarts that island at its first trainer; previously earned badges remain saved. Native ordinary stage unlocks are suppressed during Orange. A malformed campaign record is rejected rather than overwritten automatically. Keep the app installed over the old version; do not clear app data. Backups of campaign records are not yet guaranteed unless separately verified.

The source-level test validates thirteen-trainer row counts and ordering, five-stage badge unlock, no skipped preliminaries, legal-move filter invocation, retry/replay, isolation and native roster/text/portrait construction without a ROM. Physical Retroid gameplay, actual scene transitions, and portrait appearance with the real native renderer still need to be tested.
