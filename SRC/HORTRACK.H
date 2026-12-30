/* HORTRACK.H: records, limits and shared names of Horse Track.  (TTIHOR.H is the list of message numbers that BBSMSX
 * makes from TTIHOR.MSG.) */

#define RACES            14        /* races in one day                         */
#define FIELD            10        /* horses in one race                       */
#define FORMS            5         /* past races kept for a horse              */
#define PICKS            6         /* horses on one ticket                     */
#define PLACES           5         /* rows of the payoff table                 */
#define TOP_ROWS         10        /* entries of a high score table            */
#define SCRATCH          RACES     /* spare race, for swapping two entries     */

#define HORSE_NAME       20        /* a horse's name and its terminator        */
#define NO_PICK          (-10)     /* place on a ticket that is not used       */

#define HORSE_SIZE       350       /* record sizes of the Btrieve files        */
#define BET_SIZE         100
#define PLAYER_SIZE      152
#define SYSTEM_SIZE      502

/* user substates that are not message numbers */
#define ENTERING         0         /* selected the module, not yet in          */
#define WATCHING         1000      /* sees a race, input is ignored            */

/* struct bet and struct player, type */
#define WIN_BET          1
#define PLACE_BET        2
#define SHOW_BET         3
#define PERFECTA         4
#define TRIFECTA_KEY     5
#define QUINIELA         6
#define QUINIELA_BOX     7
#define TRIFECTA         8
#define TRIFECTA_BOX     9
#define SUPERFECTA       10
#define DAILY_DOUBLE     11
#define QUINIELA_DOUBLE  12
#define TRI_SUPER        13

/* who gets the text in the print buffer: send_to() */
#define TO_OTHERS        1         /* everybody else at the track              */
#define TO_OTHERS_TOLD   2         /*   the same, and tell this user           */
#define TO_TRACK         3         /* everybody at the track                   */
#define TO_WATCHERS      4         /* everybody who sees the race              */

#define NEW_JACKPOT      50000L    /* the tri-super pool starts with this      */

/* the race track, in columns */
#define FINISH_LINE      68
#define THREE_QUARTERS   45
#define ONE_QUARTER      22

struct system {                    /* TTIHORSY.DAT, one record                 */
     int number;                   /*   always 1                               */
     long wagered;                 /*   credits bet since the last reset       */
     long paid;                    /*   credits won                            */
     long max_bet;
     int max_bets;                 /*   for one user in one race               */
     long reserve;                 /*   credits a bettor must keep             */
     int use_credits;              /*   bets are paid with real credits        */
     int show_wins;                /*   tell the audit trail about payoffs     */
     int house_cut;                /*   percent                                */
     int bets;
     int wins;
     long jackpot_limit;
     int sysop_busy;               /*   somebody is in the sysop menu          */
     int race;                     /*   the current race, from 1               */
     int day;
     int betting_open;
     int race_wait;                /*   seconds between two races              */
     long race_time;               /*   when the next race starts              */
     long tax_limit;               /*   higher payoffs are taxed               */
     int day_wait;                 /*   seconds before the first race of a day */
     long jackpot_bets;            /*   bet on tri-supers since the last hit   */
     long jackpot;
     char new_name[HORSE_NAME];    /*   horse a sysop adds or deletes          */
     int new_odds;
     int new_odds_to;
     char champion[HORSE_NAME];    /*   holder of the track record             */
     int record;                   /*   its time in seconds                    */
     int ticks;                    /*   the race that is run now:              */
     int finished;                 /*     horses over the finish line          */
     int quarter_seen;             /*     positions at 1/4 and 3/4 are noted   */
     int three_quarters_seen;
     int first;                    /*     lanes of the first four, from 0      */
     int second;
     int third;
     int fourth;
     int picks_bet;                /*   horses on the ticket in hand           */
     int running;                  /*   nobody has finished yet                */
     char spare[374];
};

struct bet {                       /* TTIHORBT.DAT                             */
     char name[UIDSIZ];
     long amount;                  /*   when it is paid out: the payoff        */
     int type;
     int horse[PICKS];
     int race;
     char spare[50];
};

struct player {                    /* TTIHORPL.DAT, and a user's data online   */
     char name[UIDSIZ];
     long won;
     int percent;                  /*   won of every 100 credits bet           */
     long amount;                  /*   the bet that is being entered          */
     int type;
     int horse[PICKS];
     int unused;
     int watch;                    /*   wants to see the races                 */
     int watching;                 /*   sees one now                           */
     long wagered;
     int returning;                /*   has seen the welcome screen            */
     int race;                     /*   the race in the window on screen       */
     int betting;
     int bets[RACES];              /*   number of bets, for each race          */
     int is_sysop;                 /*   is in the sysop menu                   */
     char answer[2];               /*   letter of the bet, to show again       */
     int last_state;               /*   substate before a warning              */
     int rip;                      /*   user has RIP graphics                  */
     int page_size;                /*   the user's own page length             */
     char spare[44];
};

struct entry {                     /* a horse in one of the day's races        */
     char name[HORSE_NAME];
     int number;
     int odds;
     int odds_to;
     int position;                 /*   column on the track; later the time    */
     int first_odds;               /*   before any bet; later the lane         */
     int first_odds_to;
     int chance;                   /*   to win, in 1/10000                     */
     long starts;
     long wins;
     long places;
     long shows;
     long fourths;
     int percent;
     int post;
     int bets;
};

struct race {
     long start;                   /*   when it started                        */
     int time;                     /*   how long it takes, in seconds          */
     char grade[2];                /*   A to D, or M for maidens               */
     int horses;                   /*   number of horses of that grade         */
     int place[FIELD];
     int position[FIELD];          /*   columns, highest first                 */
     int behind[FIELD];            /*   lengths behind the horse ahead         */
     int seconds[FIELD];
     int quarter[FIELD];           /*   100*place+lengths behind at 1/4        */
     int three_quarters[FIELD];    /*   the same at 3/4                        */
     int is_changed;               /*   the odds have to be shown again        */
};

struct horse {                     /* TTIHORSS.DAT                             */
     char name[HORSE_NAME];        /*   number 0 counts the horses, see below  */
     char date[FORMS][6];          /*   the last races, latest first           */
     int day[FORMS];
     int race[FORMS];
     int best_time[FORMS];
     int post[FORMS];
     int quarter[FORMS];
     int three_quarters[FORMS];
     int finish[FORMS];
     int seconds[FORMS];
     char leader[FORMS][3][10];    /*   the first three horses                 */
     char run_grade[FORMS][2];
     long starts;                  /*   in record 0: horses of grade M         */
     long wins;                    /*                          grade D         */
     long places;                  /*                          grade C         */
     long shows;                   /*                          grade B         */
     long fourths;                 /*                          grade A         */
     char grade[2];
     int odds;
     int odds_to;
     int percent;
     int number;                   /*   within its grade                       */
     char spare[30];
};

struct score {                     /* a row of the high score screen           */
     char name[UIDSIZ];
     long value;
};

/* the current race's data; sys.race counts from 1 */
#define this_race        races[sys.race-1]
#define this_field       entries[sys.race-1]
