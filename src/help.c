/* SPDX-License-Identifier: GPL-3.0-only
 * OCT+ held: what this does. Alone, the page; with a knob turned, a button or a key pressed, that one, and it changes nothing
 * meanwhile. Part of ui.c's unit. A card holds nine lines of nineteen letters (tests/test.c reads them all); the words follow
 * web/pages/manual.html. */
typedef struct { const char *name, *says; } card_t;
#define H_LINES 9
#define H_WIDE 19
#define H_PAGES 10
#define NO_KNOB {"NO KNOB", "NOTHING ON THIS PAGE."}
static const card_t HPG[H_PAGES] = {                           /* the pages as SELECT turns them */
    {"POND", "WHERE YOU SWIM IS WHAT IT PLAYS. ACROSS IS THE CHORD, NEAR AND FAR THE MELODY. THREE BIRDS TAKE A NOTE EACH, AND YOU THE FOURTH."},
    {"LINE", "FOR PLAY ON LINE, WHERE THE BIRDS AND YOU PLAY ONE AT A TIME: THE ORDER, AND HOW MANY OCTAVES."},
    {"WAKE", "A SWIM YOU RECORDED, GOING ROUND. REC STARTS ONE AND CLOSES IT. SEQ AGAIN: THE NEXT OF THE THREE."},
    {"YUZU", "FRUIT ON THE WATER. SWIM OVER ONE AND IT RINGS, OR MOVES THE KEY. LFO DROPS ONE WHERE YOU ARE. ARP AGAIN: THE NEXT."},
    {"HARMONY", "THE KEY, THE SCALE, AND HOW A CHORD IS STACKED. THE PICTURE NAMES EACH BIRD'S NOTE."},
    {"SCALE", "ALL THE SCALES, IN GROUPS. UNDER THEM, THE NOTES FROM C. USER IS YOUR OWN: THE KEYS PUT NOTES IN AND TAKE THEM OUT."},
    {"VOICE", "THE SOUND OF THE THREE BIRDS. EDIT AGAIN: YOURS. ONCE MORE: WHAT KIND OF SOUND EACH IS."},
    {"WATER", "THE ECHO AND THE REVERB, FOR ALL OF THEM."},
    {"OUT", "WHERE A BIRD, OR YOU, PLAYS: THE FM-1, MIDI, A DEVICE ON THE HUB BY ITS NAME, CROW, JUST FRIENDS OR W/. ENV AGAIN: THE NEXT ONE."},
    {"CLOCK", "THE TEMPO AND THE SWING. WHAT FOLLOWS IT, AND WHAT IT FOLLOWS, IS IN THE SETTINGS: HOLD HOME."}};
static const card_t HKN[H_PAGES][4] = {
    {{"PLAY", "CHORD: THE BIRDS AT ONCE. SPILL: ONE AFTER ANOTHER. LINE: AN ARPEGGIO, YOU IN IT. ROAM: ONE AT RANDOM, OR NONE."}, {"RATE", "HOW OFTEN THEY PLAY."},
     {"TWIN", "A SECOND ANIMAL, MIRRORED. SIDE: THE CHORD COMES FROM ITS COLUMN. DEEP: THE MELODY RUNS AGAINST YOUR HAND."}, {"DIVE", "HOW DEEP IT SWIMS. DEEPER IS DARKER, WITH MORE ECHO AND REVERB."}},
    {{"ORDER", "BIRDS: 1, 2, 3, THEN YOU. UP, DOWN, UP AND DOWN, OR RANDOM."}, {"OCTAVES", "2 PLAYS THE SAME NOTES AGAIN, AN OCTAVE UP."}, NO_KNOB, NO_KNOB},
    {{"LENGTH", "HOW MUCH OF THE WAKE GOES ROUND."}, {"DRIFT", "HOW MANY COLUMNS IT MOVES EACH TIME ROUND."},
     {"PULL", "HOW FAST IT GOES BACK TO ITS OWN WAY AFTER YOU STEER."}, {"FADE", "HOW MANY ROUNDS UNTIL IT IS GONE. OFF: NEVER."}},
    {{"DOES", "BELL RINGS. KEY MOVES THE KEY OF THE WHOLE POND."}, {"NOTE OR BY", "THE BELL'S NOTE, OR HOW FAR IT MOVES THE KEY."},
     {"GOES", "MOOR: IT STAYS WHERE IT IS. DRIFT: IT FLOATS ALONG."}, {"VELOCITY", "HOW HARD IT RINGS."}},
    {{"ROOT", "THE KEY."}, {"SCALE", "THE NOTES THE BIRDS AND YOU MAY USE. USER, THE LAST, IS YOUR OWN: THE KEYS PUT NOTES IN AND TAKE THEM OUT."}, {"STACK", "HOW A CHORD IS BUILT: IN THIRDS, FOURTHS, FIFTHS, WIDE, OR SECONDS."}, {"LEAD", "ON: EACH BIRD GOES TO THE NEAREST NOTE OF THE NEXT CHORD. OFF: THEY MOVE TOGETHER."}},
    {{"GROUP", "THE NEXT GROUP, FROM ITS FIRST SCALE."}, {"SCALE", "ONE BY ONE. PAST THE END OF A GROUP, THE NEXT GROUP."}, NO_KNOB, NO_KNOB},
    {{"TONE", "DARK TO BRIGHT."}, {"RATIO", "WHICH OVERTONES. ON FM, LOW IS ROUND AND 3.5 IS A BELL."}, {"ATTACK", "HOW SLOWLY A NOTE COMES IN."}, {"DECAY", "HOW LONG A NOTE RINGS."}},
    {{"ECHO", "HOW LOUD THE ECHO IS."}, {"TIME", "THE GAP BETWEEN ECHOES."}, {"FEEDBACK", "HOW LONG THE ECHOES GO ON."}, {"REVERB", "HOW MUCH REVERB."}},
    {{"OUT", "WHERE THIS ONE PLAYS. FM-1 IS ITS OWN SOUND. ANYWHERE ELSE, IT IS SILENT HERE. MIDI: ALL THE DEVICES, OR THE COMPUTER. THEN EACH ONE."}, {"WHERE THERE", "THE MIDI CHANNEL, CROW'S OUTPUTS, OR THE VOICE."}, {"LENGTH", "HOW LONG A NOTE IS HELD, IN 16THS."}, {"VELOCITY", "HOW HARD IT PLAYS."}},
    {{"BPM", "THE TEMPO. A CLOCK COMING IN TAKES OVER."}, {"SWING", "50 IS EVEN. UP, EVERY OTHER 16TH COMES LATER, TO 75. CLOCKS OUT STAY EVEN. NOT WHILE CROW IS THE CLOCK."}, NO_KNOB, NO_KNOB}};
static const card_t HBT[B_COUNT] = {
    {"FX", "WATER: THE ECHO AND THE REVERB."}, {"SEL", "HARMONY: THE KEY, THE SCALE, THE CHORDS. AGAIN: THE SCALES IN A LIST."}, {"ENV", "OUT: WHERE EACH ONE PLAYS. AGAIN: THE NEXT ONE."},
    {"LFO", "DROPS A YUZU WHERE YOU ARE, OR TAKES THAT ONE OUT."}, {"EDIT", "VOICE: THE BIRDS' SOUND. AGAIN: YOURS. ONCE MORE: FM, FLUTE, REED OR PLUCK."}, {"GLO", "CLOCK: THE TEMPO. WITH SAVE HELD: DAY OR NIGHT."},
    {"HOME", "THE POND. AGAIN: LINE. HELD: THE SETTINGS. WITH SAVE HELD: THE BUILD AND THE MANUAL'S CODE."},
    {"SAVE", "TAPPED: KEEPS IT ALL. HELD, WITH SELECT: ANOTHER POND. OCT-: UNDO. FX: REDO. REC: TAP THE TEMPO. GLO: DAY OR NIGHT. OCT+: COLORS. HOME: ABOUT."},
    {"ARP", "YUZU. AGAIN: THE NEXT ONE."}, {"SEQ", "THE WAKES. AGAIN: THE NEXT ONE."}, {"PLAY", "START AND STOP. STOPPED, YOU STILL HEAR EACH PLACE YOU SWIM TO."},
    {"REC", "RECORDS YOUR SWIM INTO THE WAKE YOU CHOSE LAST, UP TO 8 BARS. AGAIN: IT CLOSES AND LOOPS."},
    {"OCT-", "THE KEYS A STEP DOWN THE POND. WITH SAVE HELD: UNDO."}, {"OCT+", "TAPPED, THE KEYS A STEP UP THE POND. HELD, THIS HELP."}};
static const card_t HLF[3] = {{"SELECT", "THE PAGES, ONE AFTER ANOTHER. WITH SAVE HELD: ANOTHER POND."}, {"ALGORITHM", "SWIMS NEAR AND FAR: YOUR MELODY. IT WORKS ON EVERY PAGE."}, {"PRESETS", "SWIMS ACROSS: THE BIRDS' CHORD. IT WORKS ON EVERY PAGE."}};
static const card_t HMV[7] = {{"DIVE", "IT GOES UNDER: DARKER, MORE ECHO AND REVERB. TAPPED, IT STAYS ON. HELD, UNTIL YOU LET GO."},
    {"TWIN", "A SECOND ANIMAL AT YOUR SIDE, MIRRORED. TAPPED, IT STAYS ON. HELD, UNTIL YOU LET GO."}, {"SPILL", "THE CHORD A NOTE AT A TIME. TAPPED, IT STAYS ON. HELD, UNTIL YOU LET GO."},
    {"HOLD", "THE BIRDS KEEP THEIR CHORD WHILE YOUR MELODY GOES ON. TAPPED, IT STAYS ON. HELD, UNTIL YOU LET GO."},
    {"BIRDS AND YOU", "SENDS THAT ONE OFF, OR CALLS IT BACK."}, {"WAKES A TO C", "STARTS THAT WAKE. AGAIN: STOPS IT. AN EMPTY ONE NEEDS REC."}, {"WHITE KEYS", "SWIM STRAIGHT TO A COLUMN: A CHORD. OCT- AND OCT+ MOVE THEM ALONG."}};
#define H_ROW "WHICH SETTING."
#define H_NIL "NOTHING IN THE SETTINGS."
static const card_t HMN[11] = {{"SETTINGS", "WHAT YOU SET ONCE. HOLD HOME AGAIN, OR PRESS OCT-, TO GO BACK TO WHERE YOU WERE. A TAP OF SAVE KEEPS IT ALL."},
    {"SELECT", H_ROW}, {"ALGORITHM", H_NIL}, {"PRESETS", H_ROW}, {"KNOB 1", H_ROW}, {"KNOB 2", "THE SETTING'S VALUE."}, {"KNOB 3", H_NIL}, {"KNOB 4", H_NIL}, {"", ""},
    {"OCT-", "BACK. WITH SAVE HELD: UNDO."}, {"OCT+", "THE NEXT VALUE. ON ABOUT, IT GOES IN. HELD, HELP."}};
static const char *su_name(int r); static const char *su_says(int r);   /* setup.c's: a row of the settings */
static const card_t HSD[5] = {{"SOUND", "WHAT KIND EACH IS. ITS TONE, RATIO, ATTACK AND DECAY ARE ON THE TWO PAGES BEFORE."}, {"THE BIRDS", "FM: ROUND TO BELL-LIKE. FLUTE: BREATH AND VIBRATO. REED: NASAL. PLUCK: BRIGHT, THEN GONE."},
    {"YOU", "YOUR OWN VOICE, THE MELODY: THE SAME FOUR TO CHOOSE FROM."}, NO_KNOB, NO_KNOB};
static const card_t HFD[5] = {{"FADERS", "MOVE A FADER AND ITS LINK COMES UP. SAVE HELD, IT IS LEARNT: HERE, BY THIS LINK. ON ANOTHER PAGE, FOR THE KNOB YOU TURNED LAST."}, {"LINK", "WHICH OF THE 24. THE LAST EIGHT ARE FREE, FOR WHAT YOU LEARN."}, {"CC", "THE CC IT LISTENS TO, ON ANY CHANNEL. A 16N SENDS 32 TO 47."},
    {"SETS", "WHAT IT MOVES. OFF: NOTHING."}, {"FROM", "WHOSE CCS COUNT: ANY, ONE DEVICE'S, OR THE TRS JACK'S."}};   /* setup.c's FADERS, in all but Achuma */
/* a card by its number: 0 the page, 1-7 the knobs from SELECT, 10-23 the buttons, 30-36 the keys */
static card_t card(int id)
{
    if (id >= 30) return HMV[id - 30];
    if ((menu_ == 1 || menu_ == 2) && (!id || id == 1 + K_2)) return (card_t){su_name(row_), su_says(row_)};   /* (KNOB 2 is its value) */
    if (menu_ == 4 && (id == 0 || (id >= 1 + K_1 && id <= 1 + K_4))) return HFD[id ? id - K_1 : 0];
    if (menu_ == 3 && !id) return (card_t){"MONITOR", "THE LAST NOTE OR MESSAGE IN AND OUT BY MIDI, WHETHER CROW IS THERE, AND THE LAST LINE TO IT AND FROM IT."};
    if (menu_ && (id < 8 || id == 10 + B_OCTD || id == 10 + B_OCTU)) return HMN[id < 8 ? id : id - 10 - B_OCTD + 9];
    if (id >= 10) return HBT[id - 10];
    if (page == PG_VOICE && vs == 2 && (!id || (id > 3 && id < 8))) return HSD[id ? id - 3 : 0];
    if (id > 3) return HKN[page_at()][id - 4];
    return id ? HLF[id - 1] : HPG[page_at()];
}
static int key_card(int k)
{
    int i;
    for (i = 0; i < 11; i++) if (BK[i] == k) return 30 + (i < 4 ? i : i < 8 ? 4 : 5);
    return 36;
}
static int h_wrap(const char *s, char w[H_LINES][H_WIDE + 1])  /* whole words; the lines, or -1: too long */
{
    int n, l, cut, i;
    for (n = 0; *s && n < H_LINES; n++) {
        for (l = cut = 0; l < H_WIDE && s[l];) { l++; if (!s[l] || s[l] == ' ') cut = l; }
        for (i = 0; i < cut; i++) w[n][i] = s[i];
        w[n][cut] = 0; s += cut;
        while (*s == ' ') s++;
    }
    return *s ? -1 : n;
}
static void help_view(void)
{
    static char w[H_LINES][H_WIDE + 1];
    const card_t c = card(help_);
    int i, n = h_wrap(c.says, w);
    inv(c.name, 2, 1, 1); text("OCT+", 120 - tw("OCT+"), 1, 2); fill(0, 9, 120, 1, 1); fill(0, 109, 120, 1, 1);
    for (i = 0; i < n; i++) text(w[i], 3, 14 + 10 * i, 1);
    text(help_ ? "LET GO TO GO BACK" : "TOUCH A CONTROL", 3, 112, 2);
}
