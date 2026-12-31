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

#ifdef GCWINNT
typedef short BTVINT;
#define USR(n)           (usroff(n))
#define USRCLS(u)        ((u)->usrcls)
#pragma pack(push, 1)
#else
typedef int BTVINT;
#define USR(n)           (&user[n])
#define USRCLS(u)        ((u)->class)
#endif

struct system {                    /* TTIHORSY.DAT, one record                 */
     BTVINT number;                 /* +0x00 Always 1. */
     long wagered;                  /* +0x02 Credits bet since the last reset. */
     long paid;                     /* +0x06 Credits won. */
     long max_bet;                  /* +0x0A Maximum credits allowed on one ticket. */
     BTVINT max_bets;               /* +0x0E Maximum tickets per user per race. */
     long reserve;                  /* +0x10 Credits a bettor must keep. */
     BTVINT use_credits;            /* +0x14 Bets are paid with real credits. */
     BTVINT show_wins;              /* +0x16 Tell the audit trail about payoffs. */
     BTVINT house_cut;              /* +0x18 House share of the wager, as a percent. */
     BTVINT bets;                   /* +0x1A Tickets written since the last reset. */
     BTVINT wins;                   /* +0x1C Winning tickets since the last reset. */
     long jackpot_limit;            /* +0x1E Threshold for capping the tri-super payout. */
     BTVINT sysop_busy;             /* +0x22 Somebody is in the sysop menu. */
     BTVINT race;                   /* +0x24 The current race, from 1. */
     BTVINT day;                    /* +0x26 Current racing day. */
     BTVINT betting_open;           /* +0x28 Whether new tickets may be accepted. */
     BTVINT race_wait;              /* +0x2A Seconds between two races. */
     long race_time;                /* +0x2C When the next race starts. */
     long tax_limit;                /* +0x30 Higher payoffs are taxed. */
     BTVINT day_wait;               /* +0x34 Seconds before the first race of a day. */
     long jackpot_bets;             /* +0x36 Bet on tri-supers since the last hit. */
     long jackpot;                  /* +0x3A Current tri-super prize pool. */
     char new_name[HORSE_NAME];     /* +0x3E Horse a sysop adds or deletes. */
     BTVINT new_odds;               /* +0x52 Numerator of the opening odds for a new horse. */
     BTVINT new_odds_to;            /* +0x54 Denominator of the opening odds for a new horse. */
     char champion[HORSE_NAME];     /* +0x56 Holder of the track record. */
     BTVINT record;                 /* +0x6A Track record in seconds. */
     BTVINT ticks;                  /* +0x6C Update ticks elapsed in the current race. */
     BTVINT finished;               /* +0x6E Horses over the finish line. */
     BTVINT quarter_seen;           /* +0x70 Whether the first checkpoint was recorded. */
     BTVINT three_quarters_seen;    /* +0x72 Whether positions at the second checkpoint were recorded. */
     BTVINT first;                  /* +0x74 Zero-based lane of the winner. */
     BTVINT second;                 /* +0x76 Runner-up lane. */
     BTVINT third;                  /* +0x78 Third-place lane. */
     BTVINT fourth;                 /* +0x7A Fourth-place lane. */
     BTVINT picks_bet;              /* +0x7C Horses on the ticket in hand. */
     BTVINT running;                /* +0x7E Nobody has finished yet. */
     char spare[374];               /* +0x80 Unused tail of the on-disk record. */
};

struct bet {                       /* TTIHORBT.DAT                             */
     char name[UIDSIZ];             /* +0x00 User ID of the bettor who owns the ticket. */
     long amount;                   /* +0x1E Ticket stake before settlement, payout afterward. */
     BTVINT type;                   /* +0x22 Wager category for the ticket. */
     BTVINT horse[PICKS];           /* +0x24 Selected horses in ticket order. */
     BTVINT race;                   /* +0x30 Race number assigned to the ticket. */
     char spare[50];                /* +0x32 Unused tail of the on-disk record. */
};

struct player {                    /* TTIHORPL.DAT, and a user's data online   */
     char name[UIDSIZ];             /* +0x00 User ID used as the Btrieve player key. */
     long won;                      /* +0x1E Credits won by the account. */
     BTVINT percent;                /* +0x22 Won of every 100 credits bet. */
     long amount;                   /* +0x24 Stake on the ticket being entered. */
     BTVINT type;                   /* +0x28 Wager category for the ticket. */
     BTVINT horse[PICKS];           /* +0x2A Selected horses in ticket order. */
     BTVINT unused;                 /* +0x36 Unused player record slot. */
     BTVINT watch;                  /* +0x38 Wants to see the races. */
     BTVINT watching;               /* +0x3A Whether the caller is on the live race screen. */
     long wagered;                  /* +0x3C Total credits wagered by this bettor. */
     BTVINT returning;              /* +0x40 Has seen the welcome screen. */
     BTVINT race;                   /* +0x42 The race in the window on screen. */
     BTVINT betting;                /* +0x44 Whether the bettor is entering a ticket. */
     BTVINT bets[RACES];            /* +0x46 Number of bets, for each race. */
     BTVINT is_sysop;               /* +0x62 Is in the sysop menu. */
     char answer[2];                /* +0x64 Letter of the bet, to show again. */
     BTVINT last_state;             /* +0x66 Substate before a warning. */
     BTVINT rip;                    /* +0x68 User has RIP graphics. */
     BTVINT page_size;              /* +0x6A The user's own page length. */
     char spare[44];                /* +0x6C Unused tail of the on-disk record. */
};

#ifdef GCWINNT
#pragma pack(pop)
#endif

struct entry {                     /* a horse in one of the day's races        */
     char name[HORSE_NAME];         /* Horse name displayed on the race card. */
     int number;                    /* Horse number within its grade. */
     int odds;                      /* Numerator of the current fractional odds. */
     int odds_to;                   /* Denominator of the current fractional odds. */
     int position;                  /* Column on the track; later the time. */
     int first_odds;                /* Opening odds numerator, then original lane at the finish. */
     int first_odds_to;             /* Denominator of the opening fractional odds. */
     int chance;                    /* Implied probability of winning in ten-thousandths. */
     long starts;                   /* Number of starts. */
     long wins;                     /* Number of first-place finishes. */
     long places;                   /* Number of second-place finishes. */
     long shows;                    /* Number of third-place finishes. */
     long fourths;                  /* Number of fourth-place finishes. */
     int percent;                   /* Horse percentage copied into the daily race card. */
     int post;                      /* Starting post for the horse. */
     int bets;                      /* Tickets backing the entrant. */
};

struct race {
     long start;                    /* When it started. */
     int time;                      /* How long it takes, in seconds. */
     char grade[2];                 /* A to D, or M for maidens. */
     int horses;                    /* Number of horses of that grade. */
     int place[FIELD];              /* Assigned place for each lane, including ties. */
     int position[FIELD];           /* Columns, highest first. */
     int behind[FIELD];             /* Lengths behind the horse ahead. */
     int seconds[FIELD];            /* Finish times by original lane. */
     int quarter[FIELD];            /* 100*place+lengths behind at 1/4. */
     int three_quarters[FIELD];     /* Place times 100 plus lengths behind at three quarters. */
     int is_changed;                /* The odds have to be shown again. */
};

#ifdef GCWINNT
#pragma pack(push, 1)
#endif

struct horse {                     /* TTIHORSS.DAT                             */
     char name[HORSE_NAME];         /* +0x00 Horse name. Record zero stores grade totals. */
     char date[FORMS][6];           /* +0x14 The last races, latest first. */
     BTVINT day[FORMS];             /* +0x32 Past racing day for each form row. */
     BTVINT race[FORMS];            /* +0x3C Race number for each form row. */
     BTVINT best_time[FORMS];       /* +0x46 Track time stored with each past run. */
     BTVINT post[FORMS];            /* +0x50 Starting post for the horse. */
     BTVINT quarter[FORMS];         /* +0x5A Position and gap at the first checkpoint. */
     BTVINT three_quarters[FORMS];  /* +0x64 Position and gap at the second checkpoint. */
     BTVINT finish[FORMS];          /* +0x6E Finishing place for each past run. */
     BTVINT seconds[FORMS];         /* +0x78 Gap in seconds recorded for each past run. */
     char leader[FORMS][3][10];     /* +0x82 The first three horses. */
     char run_grade[FORMS][2];      /* +0x118 Grade eligibility of each past race. */
     long starts;                   /* +0x122 Career starts. Record zero stores the maiden count. */
     long wins;                     /* +0x126 Career wins. Record zero stores the grade D count. */
     long places;                   /* +0x12A Career seconds. Record zero stores the grade C count. */
     long shows;                    /* +0x12E Career thirds. Record zero stores the grade B count. */
     long fourths;                  /* +0x132 Career fourths. Record zero stores the grade A count. */
     char grade[2];                 /* +0x136 Horse's current racing grade. */
     BTVINT odds;                   /* +0x138 Numerator of the current fractional odds. */
     BTVINT odds_to;                /* +0x13A Denominator of the current fractional odds. */
     BTVINT percent;                /* +0x13C Horse performance percentage. */
     BTVINT number;                 /* +0x13E Within its grade. */
     char spare[30];                /* +0x140 Unused tail of the on-disk record. */
};

#ifdef GCWINNT
#pragma pack(pop)
#endif

struct score {                     /* a row of the high score screen           */
     char name[UIDSIZ];             /* User ID displayed on the leaderboard. */
     long value;                    /* Credits won or payout percentage for the ranking. */
};

/* the current race's data; sys.race counts from 1 */
#define this_race        races[sys.race-1]
#define this_field       entries[sys.race-1]
