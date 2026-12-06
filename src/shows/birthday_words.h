// The birthday show's words. Edit freely, then rebuild and upload. The names come from the
// phone page.
// Use capital letters, digits and  ! ? . , ' - & : / ( )  (lowercase shows as capitals).
#pragma once
#include "../platform.h"

static const char MSG_AND[] PROGMEM = "&";
static const char MSG_HAPPY[] PROGMEM = "HAPPY";
static const char MSG_BIRTHDAY[] PROGMEM = "BIRTHDAY";
static const char MSG_WISH[] PROGMEM = "WISH!";
static const char MSG_HOORAY[] PROGMEM = "HOORAY!";
static const char MSG_SURPRISE[] PROGMEM = "SURPRISE!";
static const char MSG_NOM[] PROGMEM = "NOM!";
static const char MSG_BURP[] PROGMEM = "BURP!";
static const char MSG_TOOT[] PROGMEM = "TOOT!";

// Two of these scroll by on each pass of the show, in order, with a little parade behind them.
static const char J0[] PROGMEM = "MORE CANDLES, MORE WISHES!";
static const char J1[] PROGMEM = "YOU'RE NOT OLD, YOU'RE VINTAGE";
static const char J2[] PROGMEM = "LEGENDS ARE BORN ON DAYS LIKE THIS";
static const char J3[] PROGMEM = "AGE IS JUST A NUMBER... A REALLY BIG ONE";
static const char J4[] PROGMEM = "CAUTION: THIS MANY CANDLES MAY SET OFF THE SMOKE ALARM";
static const char J5[] PROGMEM = "GREAT MINDS THINK ALIKE: CAKE FIRST";
static const char J6[] PROGMEM = "CAKE CALORIES DON'T COUNT TODAY";
static const char J7[] PROGMEM = "ANOTHER YEAR WISER (ALLEGEDLY)";
static const char J8[] PROGMEM = "STILL YOUNG AT HEART (THE KNEES DISAGREE)";
static const char J9[] PROGMEM = "HIP HIP HOORAY!";
static const char J10[] PROGMEM = "WE TRIED TO COUNT THE CANDLES. WE LOST COUNT";
static const char J11[] PROGMEM = "THE CANDLES COST MORE THAN THE CAKE";
static const char J12[] PROGMEM = "CONGRATS ON BEING OLDER THAN YOU'VE EVER BEEN";
static const char J13[] PROGMEM = "OLD? NO WAY - CLASSIC EDITION!";
static const char J14[] PROGMEM = "AGE IMPROVES WINE, CHEESE AND BIRTHDAY STARS";
static const char J15[] PROGMEM = "BIRTHDAY RULE: EAT CAKE FIRST, ASK QUESTIONS LATER";
static const char J16[] PROGMEM = "WARNING: BIRTHDAY STARS MAY NAP AFTER CAKE";
static const char J17[] PROGMEM = "CAREFUL WITH THE CANDLES - WE DON'T HAVE A FIRE PERMIT";

static const char *const JOKES[] PROGMEM = {
  J0, J1, J2, J3, J4, J5, J6, J7, J8, J9, J10, J11, J12, J13, J14, J15, J16, J17 };
#define JOKE_COUNT (sizeof(JOKES) / sizeof(JOKES[0]))

// Roasts for whoever has a birthday today. {NAME} becomes their name and {AGE} the age they turn
// (roasts with {AGE} are skipped for anyone without a birth year on the phone page). Every roast
// names the person, so you can tell who it's for when two share the day, and says "YOU", never
// "HE" or "SHE". Keep them good-natured: the neighbors can read them too. Personal roasts go in
// the Pi's roasts file instead (see the README), never here.
static const char R0[] PROGMEM = "{NAME} IS {AGE} TODAY. WE CHECKED TWICE - IT'S NOT A TYPO!";
static const char R1[] PROGMEM = "{NAME}, YOU DON'T LOOK {AGE}. YOU LOOK LIKE YOU NEED A NAP.";
static const char R2[] PROGMEM = "{NAME}'S BIRTHDAY WISH LIST: SNACKS, A NAP, AND FOR US TO STOP ROASTING. 2 OUT OF 3!";
static const char R3[] PROGMEM = "WE'D ROAST {NAME} HARDER, BUT {NAME} IS ALREADY WELL DONE.";
static const char R4[] PROGMEM = "{NAME}: OLD ENOUGH TO KNOW BETTER, YOUNG ENOUGH TO DO IT ANYWAY.";
static const char R5[] PROGMEM = "CALM DOWN, {NAME}. IT'S A BIRTHDAY, NOT A CORONATION.";
static const char R6[] PROGMEM = "{NAME}, YOUR GROUP CHAT CALLED. THEY'RE STILL WAITING FOR YOU TO REPLY.";
static const char R7[] PROGMEM = "{NAME} HAS BEEN 5 MINUTES AWAY SINCE THE DAY {NAME} WAS BORN.";
static const char R8[] PROGMEM = "{NAME}, THE SMOKE ALARM IS FOR THE CANDLES, NOT YOUR COOKING. THIS TIME.";
static const char R9[] PROGMEM = "{NAME}: {AGE} YEARS OF BEING EVERYONE'S FAVORITE. ALLEGEDLY.";
static const char R10[] PROGMEM = "BREAKING NEWS: {NAME} TURNS {AGE}. MORE AT 11, AFTER {NAME}'S NAP.";
static const char R11[] PROGMEM = "{NAME}, MAKE A WISH. ANYTHING BUT A PHONE CHARGER - WE KNOW YOU'LL LOSE IT.";
static const char *const ROASTS_ANY[] PROGMEM = {R0, R1, R2, R3, R4, R5, R6, R7, R8, R9, R10, R11};

// Turning 21
static const char T21_0[] PROGMEM = "{NAME} IS 21 AND STILL CALLS HOME TO ASK HOW TO BOIL AN EGG.";
static const char T21_1[] PROGMEM = "{NAME}, 21 MEANS YOU CAN ORDER A DRINK. IT DOESN'T MEAN YOU CAN HANDLE ONE.";
static const char T21_2[] PROGMEM = "21 TODAY: {NAME} IS LEGALLY AN ADULT IN EVERY STATE. MENTALLY, WE'RE STILL WAITING.";
static const char T21_3[] PROGMEM = "{NAME}, AT 21 YOU CAN RENT A... NOPE, STILL CAN'T RENT A CAR. KEEP TRYING.";
static const char T21_4[] PROGMEM = "HAPPY 21ST {NAME}! THE DESIGNATED DRIVER HAS BEEN NOTIFIED. AND WARNED.";
static const char T21_5[] PROGMEM = "{NAME} IS 21: OLD ENOUGH TO DRINK, STILL TOO YOUNG TO PAY FOR IT.";
static const char T21_6[] PROGMEM = "{NAME}, 21 IS WHEN HANGOVERS START TAKING NOTES.";
static const char T21_7[] PROGMEM = "21 YEARS OLD AND {NAME} STILL CAN'T FOLD A FITTED SHEET. NOBODY CAN, BUT STILL.";
static const char T21_8[] PROGMEM = "21 CANDLES ON {NAME}'S CAKE, AND ONE MORE FOR LUCK. YOU'LL NEED IT.";
static const char T21_9[] PROGMEM = "{NAME}, 21 IS THE BIG ONE. EVERY BIRTHDAY AFTER THIS IS A LITTLE LESS EXCITING.";
static const char *const ROASTS_21[] PROGMEM = {
  T21_0, T21_1, T21_2, T21_3, T21_4, T21_5, T21_6, T21_7, T21_8, T21_9};

// Turning 26
static const char T26_0[] PROGMEM = "{NAME} IS 26: OFFICIALLY OFF MOM AND DAD'S HEALTH INSURANCE. WALK CAREFULLY!";
static const char T26_1[] PROGMEM = "{NAME} IS 26: OLD ENOUGH TO RENT A CAR, STILL NOT TRUSTED WITH THE GOOD SCISSORS.";
static const char T26_2[] PROGMEM = "26 TODAY: {NAME} IS NOW CLOSER TO 30 THAN TO 21. SORRY, WE DID THE MATH.";
static const char T26_3[] PROGMEM = "{NAME}, AT 26 YOUR BACK CRACKS LOUDER THAN THE FIREWORKS.";
static const char T26_4[] PROGMEM = "{NAME} AT 26: A BIG NIGHT OUT MEANS HOME BY 10.";
static const char T26_5[] PROGMEM = "QUARTER-LIFE CRISIS UPDATE: {NAME} IS 26 AND BUYING HOUSE PLANTS TO FEEL IN CONTROL.";
static const char T26_6[] PROGMEM = "{NAME}, 26 IS THE AGE WHEN A GOOD NIGHT'S SLEEP BECOMES THE PARTY.";
static const char T26_7[] PROGMEM = "{NAME} IS 26! STILL YOUNG ENOUGH FOR THE KIDS' TABLE. WE SAVED YOU A SEAT.";
static const char T26_8[] PROGMEM = "26 CANDLES? {NAME}, THAT'S NOT A CAKE, THAT'S A FIRE HAZARD.";
static const char T26_9[] PROGMEM = "{NAME} AT 26: OLD ENOUGH TO GIVE ADVICE, YOUNG ENOUGH THAT NOBODY TAKES IT.";
static const char *const ROASTS_26[] PROGMEM = {
  T26_0, T26_1, T26_2, T26_3, T26_4, T26_5, T26_6, T26_7, T26_8, T26_9};

// The roasts for a particular age, mixed in with ROASTS_ANY. Add an age by adding a list above
// and a line here.
struct AgeRoasts {
  uint8_t age;
  const char *const *lines;
  uint8_t count;
};
#define COUNT_OF(a) (sizeof(a) / sizeof((a)[0]))
static const AgeRoasts ROASTS_BY_AGE[] = {
  {21, ROASTS_21, COUNT_OF(ROASTS_21)},
  {26, ROASTS_26, COUNT_OF(ROASTS_26)},
};
