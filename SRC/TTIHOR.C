/* TTIHOR.C: Horse Track for The Major BBS 6 (DOS), by Tessier Technologies, release of 1995-05-09.
 *
 * Rebuilt from TTIHOR.DLL.  The names and comments are ours; message names come from TTIHOR.MSG.  Remarks that start
 * with "Original:" mark behaviour that looks like a mistake and is kept as it is. */
#include "gcomm.h"
#include "majorbbs.h"
#ifdef GCWINNT
#include <stdlib.h>
#include <time.h>
#include <mem.h>
#endif
#include "ttihor.h"
#include "hortrack.h"

#define CLEAR_SCREEN     "\x1B[1;35;40m\x1B[2J\x1B[1;1H"
#define PURPLE           "\x1B[35m"
#define his_or_her(acc)  ((acc)->sex == 'M' ? "his" : "her")

void EXPORT init__horini(void);
int track_logon(void);
int track_input(void);
void track_hangup(void);
void track_shutdown(void);

void warn_bettors(void);
void close_betting(void);
void clear_windows(void);
void start_race(void);
void run_race(void);
void end_race(void);
void rank_horses(void);
void show_places(void);
int lane_bright(int lane);
int lane_color(int lane);
void refund_bets(void);
void save_system(void);
void load_system(void);
void load_player(void);
void show_welcome(void);
void send_to(int who);
void list_others(void);
void make_races(void);
void note_entry(int race, int post, long number);
void sysop_menu(void);
void move_cursor(int row, int column);
int pick(int count);
void show_entries(int race);
void show_results(int race);
int is_entered(long number, int race);
void show_program(int race);
void show_horse(int post);
void note_lengths(void);
void note_quarter(void);
void note_three_quarters(void);
void update_horses(void);
int is_fading(void);
void show_board(int race);
void show_quinielas(int race);
int in_range(int count);
void show_credits(void);
int no_duplicates(int count);
int pairs_differ(void);
int triples_differ(void);
void show_extra_bet(int race);
int set_extra_bet(int race);
void figure_payoffs(void);
void sort_entries(void);
void note_times(void);
void show_payoffs(void);
void pay_next_bet(void);
void pay_absent_player(void);
void figure_win(void);
int is_tri_super(void);
int is_quiniela_double(void);
int trifecta_key_tickets(void);
int is_trifecta(void);
int quiniela_box_tickets(void);
int trifecta_box_tickets(void);
void list_bets(int race);
void show_bet(int type);
void show_watchers_bets(void);
void show_race_bets(void);
void draw_bet(int row, int type);
int chance_of(int odds, int odds_to);
void move_odds(void);
int odds_of(int chance);
int odds_to_of(int chance);
void refresh_windows(void);
void draw_odds(int race);
void send_to_bettors(int race);
void echo_on(int race);
void show_leaders(void);
void show_high_scores(void);
void save_players(void);
void name_bet(void);
void scan_users(void);
void reset_scores(void);
int is_activated(void);
int speed_of(int lane);
void look_up_horse(void);
void show_preview(void);
void show_post_time(void);
void quick_bet(void);
void show_quick_odds(void);
int race_of(char *name);
int post_of(char *name, int race);
void show_rip_program(void);
void show_rip_horse(int post);
char *rip_number(int value);
void rip_erase(int lane, int column);
void rip_draw(int lane, int column);
int rip_x(int column);
void skip_spaces(void);
void log_payoff(char *name, long amount, int type, long wager);
void log_bet(char *name, long amount, int type);
void set_percent(struct player *who);
void show_score(void);
void ask_again(void);
void take_bet(void);
void enter_track(void);

/* Module descriptor and BBS callbacks. */
struct module track_module = {
     "",                           /* the name comes from TTIHOR.MDF           */
     track_logon,
     track_input,
     dfsthn,
     NULL,
     NULL,
     track_hangup,
     NULL,
     NULL,
     track_shutdown
};

int module_number;                  /* BBS state assigned at module registration. */
#ifdef GCWINNT
HMCVFILE messages;                  /* Compiled Horse Track message catalog. */
#else
FILE *messages;                     /* Compiled Horse Track message catalog. */
#endif
BTVFILE *horse_file;                /* Btrieve handle for horse records and grade counts. */
BTVFILE *bet_file;                  /* Btrieve handle for outstanding tickets. */
BTVFILE *player_file;               /* Btrieve handle for player betting records. */
BTVFILE *system_file;               /* Btrieve handle for the singleton track record. */
struct horse horse;                 /* Working record for horse file operations. */
struct race races[RACES+1];         /* Daily race states plus a scratch slot. */
long entered[RACES*FIELD];         /* horses that run today                    */
unsigned long payoff[PLACES][5];   /* for 10 credits, see figure_payoffs()     */
int first_lane;                    /* lanes of the first four in the race that */
int second_lane;                   /*   is paid out                            */
int third_lane;                     /* Third-place lane in the race being settled. */
int fourth_lane;                    /* Fourth-place lane in the race being settled. */
int is_led;                        /* the first leader has been announced      */
int log_wins;                       /* Enable payout logging. */
int log_bets;                       /* Enable wager logging. */
struct entry entries[RACES+1][FIELD]; /* Daily race cards plus a scratch card. */
struct player *players;            /* everybody's, by channel                  */
struct player *cur;                /* this user's data                         */
struct player player;               /* Working record for offline bettors and score scans. */
struct bet bet;                     /* Working ticket for database operations and settlement. */
struct system sys;                  /* Live track state backed by the system record. */
char activation_code[15];           /* Configured activation option. */
int logon_alert;                    /* Enable the track announcement at BBS logon. */
char *sysop_password;               /* Configured credential for the track administration menu. */

/* Register the module, open its data files, load track state, and schedule racing. */
void EXPORT init__horini(void)
{
     int i;
     int delay;                     /* Seconds until the initial race. */

     stzcpy(track_module.descrp, gmdnam("TTIHOR.MDF"), MNMSIZ);
     module_number = register_module(&track_module);
     messages = opnmsg("TTIHOR.MCV");
     setmbk(messages);
     horse_file = opnbtv("TTIHORSS.DAT", HORSE_SIZE);
     bet_file = opnbtv("TTIHORBT.DAT", BET_SIZE);
     player_file = opnbtv("TTIHORPL.DAT", PLAYER_SIZE);
     system_file = opnbtv("TTIHORSY.DAT", SYSTEM_SIZE);
#ifdef GCWINNT
     if ((players = (struct player *)malloc((size_t)nterms*sizeof(struct player))) == NULL) {
#else
     if ((players = (struct player *)farmalloc((long)nterms*sizeof(struct player))) == NULL) {
#endif
          catastro("INIEML: NOT ENOUGH MEMORY");
     }
     for (i = 0 ; i < nterms ; i++) {
          setmem(&players[i], sizeof(struct player), 0);
     }
     logon_alert = ynopt(LOGINM);
     strcpy(activation_code, stgopt(ACTCOD));
     sysop_password = stgopt(SYSPWD);
     log_wins = ynopt(USEFIL);
     log_bets = ynopt(USEFIL2);
     load_system();
     refund_bets();
     make_races();
     delay = sys.race_wait-180;
     sys.race_time = time(NULL)+(long)sys.race_wait;
     rtkick(30, refresh_windows);
     rtkick(delay, warn_bettors);
}

/* Notify callers about the track and its upcoming post time. */
int track_logon(void)
{
     long minutes;                  /* Minutes until the advertised post time. */

     setmbk(messages);
     setbtv(horse_file);
     if (logon_alert) {
          minutes = (sys.race_time-time(NULL))/60L+1L;
          prfmsg(TRYTRK, sys.day, sys.race, l2as(minutes));
          outprf(usrnum);
     }
     load_player();
     return 0;
}

/* Dispatch track commands and betting, horse, and sysop prompts. */
int track_input(void)
{
     int number;                    /* Numeric response interpreted by the active prompt. */
     int i;
     long amount;                   /* Credit amount entered in the active prompt. */
     char grade[2];                 /* Grade letter with room for its terminator. */

     setmbk(messages);
     cur = &players[usrnum];
     switch (usrptr->substt) {
     case ENTERING:
          if (!is_activated()) {
               if (usrptr->flags&MASTER) {
                    prfmsg(SYSREG);
               }
               else {
                    prfmsg(NOTREG);
               }
               return 0;
          }
          enter_track();
          break;
     case TELECO:
          if (margc == 0) {
               list_others();
               number = (sys.race_time-time(NULL))/60L+1;
               prfmsg(RACETI, sys.race, sys.day, number);
               break;
          }
          if (margc >= 2 && sameas(margv[0], "SCORE")) {
               show_score();
               break;
          }
          if (margc == 1) {
               if (sameas("X", margv[0])) {
                    prfmsg(EXTUSR, usaptr->userid, his_or_her(usaptr));
                    send_to(TO_OTHERS);
                    prfmsg(HOREXT);
                    btupmt(usrnum, 0);
                    usaptr->scnbrk = cur->page_size;
                    rstrxf();
                    return 0;
               }
               if (sameas("QO", margv[0])) {
                    show_quick_odds();
                    break;
               }
               if (sameas("HIGH", margv[0])) {
                    show_high_scores();
                    break;
               }
               if (sameas("SCAN", margv[0])) {
                    scan_users();
                    break;
               }
               if (sameas("HELP", margv[0]) || sameas("?", margv[0])) {
                    prfmsg(TOPSCR);
                    prfmsg(HELPSC);
                    prfmsg(TOPRES);
                    break;
               }
               if (sameas("SCORE", margv[0])) {
                    prfmsg(SCORED, l2as(cur->won), l2as(cur->wagered), cur->percent);
                    break;
               }
               if (sameas("CREDITS", margv[0])) {
                    prfmsg(CREDIT, l2as(usaptr->creds));
                    break;
               }
               if (sameas("BET", margv[0])) {
                    if (sys.betting_open) {
                         prfmsg(BETGUP, usaptr->userid, his_or_her(usaptr));
                         send_to(TO_OTHERS);
                         btupmt(usrnum, 0);
                         prfmsg(BETIN1);
                         if (!cur->rip) {
                              show_post_time();
                         }
                         outprf(usrnum);
                         cur->betting = 1;
                         cur->race = sys.race;
                         prfmsg(BETRAC, sys.race);
                         prfmsg(BETGRA, races[sys.race-1].grade);
                         outprf(usrnum);
                         show_board(sys.race-1);
                         outprf(usrnum);
                         clrprf();
                         show_quinielas(sys.race-1);
                         outmlt(usrnum);
                         clrmlt();
                         show_extra_bet(sys.race);
                         show_credits();
                         prfmsg(MFIELDS);
                         prfmsg(usrptr->substt = BETWIN);
                         btumil(usrnum, 2);
                         usrptr->flags |= NOINJO;
                    }
                    else {
                         prfmsg(BETCLS);
                    }
                    break;
               }
               if (sameas("BETS", margv[0])) {
                    prfmsg(TOPSCR);
                    list_bets(sys.race);
                    prfmsg(TOPRES);
                    break;
               }
               if (sameas("PREVIEW", margv[0])) {
                    show_preview();
                    break;
               }
               if (sameas("PROGRAM", margv[0])) {
                    prfmsg(PROGUP, usaptr->userid, his_or_her(usaptr));
                    send_to(TO_OTHERS);
                    usrptr->flags |= NOINJO;
                    btupmt(usrnum, 0);
                    cur->race = sys.race;
                    if (!cur->rip) {
                         btumil(usrnum, 2);
                         prfmsg(PROGM1);
                         show_post_time();
                         outprf(usrnum);
                         show_program(sys.race);
                         outprf(usrnum);
                         prfmsg(usrptr->substt = PRORAC, sys.race);
                    }
                    else {
                         prfmsg(usrptr->substt = RIPPRO);
                         show_rip_program();
                    }
                    break;
               }
               if (sameas("PAYOFF", margv[0])) {
                    prfmsg(TOPSCR);
                    if (sys.race != 1) {
                         show_payoffs();
                    }
                    else {
                         prfmsg(NOPPAY);
                    }
                    prfmsg(TOPRES);
                    break;
               }
               if (sameas(sysop_password, margv[0]) && hasmkey(KEYNAM)) {
                    if (sys.sysop_busy) {
                         prfmsg(SORUSED);
                         break;
                    }
                    cur->is_sysop = 1;
                    sys.sysop_busy = 1;
                    prfmsg(GONEUP, usaptr->userid);
                    send_to(TO_OTHERS);
                    usrptr->flags |= NOINJO;
                    sysop_menu();
                    break;
               }
               if (sameas(margv[0], "SHOWRACE")) {
                    prfmsg(TOPSCR);
                    show_entries(sys.race);
                    prfmsg(TOPRES);
                    break;
               }
               if (sameas("WATCH", margv[0])) {
                    if (cur->watch) {
                         prfmsg(YWATON);
                    }
                    else {
                         prfmsg(YWATOF);
                    }
                    break;
               }
          }
          if (margc == 2) {
               if (sameas("BETS", margv[0])) {
                    number = atol(margv[1]);
                    if (number < sys.race || number > RACES) {
                         prfmsg(INVRAC);
                         break;
                    }
                    list_bets(number);
                    break;
               }
               if (sameas("HELP", margv[0]) && sameas("BET", margv[1])) {
                    prfmsg(HELPBT);
                    outprf(usrnum);
                    prfmsg(HELPB2);
                    break;
               }
               if (sameas("HELP", margv[0]) && sameas("QB", margv[1])) {
                    prfmsg(QIKBETH);
                    break;
               }
               if (sameas("QB", margv[0]) && sameas("HELP", margv[1])) {
                    prfmsg(QIKBETH);
                    break;
               }
               if (sameas("WATCH", margv[0])) {
                    if (sameas("ON", margv[1])) {
                         if (usaptr->ansifl&ANSON) {
                              prfmsg(WTCHON);
                              cur->watch = 1;
                         }
                         else {
                              prfmsg(CNTANS);
                              cur->watch = 0;
                         }
                         break;
                    }
                    if (sameas("OFF", margv[1])) {
                         prfmsg(WTCHOF);
                         cur->watch = 0;
                         break;
                    }
               }
               if (sameas(margv[0], "LISTRACE")) {
                    number = atol(margv[1]);
                    if (number < 1 || number > RACES) {
                         prfmsg(INVALD);
                         break;
                    }
                    prfmsg(TOPSCR);
                    if (number < sys.race) {
                         show_results(number);
                    }
                    else {
                         show_entries(number);
                    }
                    prfmsg(TOPRES);
                    break;
               }
          }
          if (sameas(margv[0], "LOOKUP") && margc > 1) {
               look_up_horse();
               break;
          }
          if (margc > 3 && sameas(margv[0], "QB")) {
               quick_bet();
               break;
          }
          rstrin();
          send_to(TO_OTHERS_TOLD);
          break;
     case RIPPRO:
          if (margc == 0) {
               break;
          }
          if (sameas(margv[0], "X")) {
               usrptr->flags &= ~NOINJO;
               prfmsg(PROGBK, usaptr->userid, his_or_her(usaptr));
               btumil(usrnum, 150);
               send_to(TO_OTHERS);
               prf(CLEAR_SCREEN);
               prfmsg(RIPSCR);
               list_others();
               prfmsg(usrptr->substt = TELECO);
               btupmt(usrnum, ':');
               break;
          }
          if (margc != 2) {
               break;
          }
          if (sameas(margv[0], "RIPRACE")) {
               cur->race = atol(margv[1]);
               show_rip_program();
               break;
          }
          if (sameas(margv[0], "RP")) {
               show_rip_horse(atol(margv[1]));
               break;
          }
          break;
     case PRORAC:
          if (margc == 0) {
               prfmsg(usrptr->substt = PROPOS);
               btumil(usrnum, 1);
               break;
          }
          if (sameas(margv[0], "X")) {
               usrptr->flags &= ~NOINJO;
               prfmsg(PROGBK, usaptr->userid, his_or_her(usaptr));
               btumil(usrnum, 150);
               send_to(TO_OTHERS);
               prf(CLEAR_SCREEN);
               list_others();
               prfmsg(usrptr->substt = TELECO);
               btupmt(usrnum, ':');
               break;
          }
          number = atol(margv[0]);
          if (number < 1 || number > RACES) {
               prfmsg(PRORAC, cur->race);
               break;
          }
          if (cur->race == number) {
               prfmsg(usrptr->substt = PROPOS);
               btumil(usrnum, 1);
               break;
          }
          cur->race = number;
          show_program(number);
          outprf(usrnum);
          prfmsg(usrptr->substt = PROPOS);
          btumil(usrnum, 1);
          break;
     case PROPOS:
          if (margc == 0) {
               prfmsg(usrptr->substt = PRORAC, cur->race);
               btumil(usrnum, 2);
               break;
          }
          if (sameas(margv[0], "X")) {
               usrptr->flags &= ~NOINJO;
               prfmsg(PROGBK, usaptr->userid, his_or_her(usaptr));
               btumil(usrnum, 150);
               send_to(TO_OTHERS);
               prf(CLEAR_SCREEN);
               list_others();
               prfmsg(usrptr->substt = TELECO);
               btupmt(usrnum, ':');
               break;
          }
          number = atol(margv[0]);
          if (number < 0 || number > FIELD-1) {
               prfmsg(PROPOS);
               break;
          }
          show_horse(number);
          prfmsg(usrptr->substt = PROPOS);
          break;
     case BETWIN:
          if (margc == 0) {
               prfmsg(BETWIN);
               break;
          }
          if (sameas(margv[0], "X")) {
               usrptr->flags &= ~NOINJO;
               prfmsg(BETTBK, usaptr->userid, his_or_her(usaptr));
               btumil(usrnum, 150);
               send_to(TO_OTHERS);
               prf(CLEAR_SCREEN);
               if (cur->rip) {
                    prfmsg(RIPSCR);
               }
               list_others();
               prfmsg(usrptr->substt = TELECO);
               btupmt(usrnum, ':');
               cur->betting = 0;
               break;
          }
          number = atol(margv[0]);
          if (number > 0 && number < RACES+1) {
               if (number < sys.race) {
                    prfmsg(BETWIN);
                    break;
               }
               cur->race = number;
               prfmsg(BETRAC, number);
               prfmsg(BETGRA, races[cur->race-1].grade);
               outprf(usrnum);
               show_board(cur->race-1);
               outprf(usrnum);
               clrprf();
               show_quinielas(cur->race-1);
               outmlt(usrnum);
               clrmlt();
               show_extra_bet(cur->race);
               prfmsg(BETWIN);
               break;
          }
          if (cur->bets[cur->race-1] >= sys.max_bets) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, spr("Only allowed %d bets!", sys.max_bets));
               break;
          }
          number = atol(margv[0]);
          setmem(cur->answer, 2, 0);
          strcpy(cur->answer, margv[0]);
          if (sameas(margv[0], "A")) {
               cur->type = WIN_BET;
               show_credits();
               btumil(usrnum, 7);
               prfmsg(usrptr->substt = ENTBET);
               break;
          }
          if (sameas(margv[0], "B")) {
               cur->type = PLACE_BET;
               show_credits();
               btumil(usrnum, 7);
               prfmsg(usrptr->substt = ENTBET);
               break;
          }
          if (sameas(margv[0], "C")) {
               cur->type = SHOW_BET;
               show_credits();
               btumil(usrnum, 7);
               prfmsg(usrptr->substt = ENTBET);
               break;
          }
          if (sameas(margv[0], "D")) {
               cur->type = PERFECTA;
               show_credits();
               btumil(usrnum, 7);
               prfmsg(usrptr->substt = ENTBET);
               break;
          }
          if (sameas(margv[0], "E")) {
               cur->type = QUINIELA;
               show_credits();
               btumil(usrnum, 7);
               prfmsg(usrptr->substt = ENTBET);
               break;
          }
          if (sameas(margv[0], "F")) {
               cur->type = QUINIELA_BOX;
               show_credits();
               btumil(usrnum, 7);
               prfmsg(usrptr->substt = ENTBET);
               break;
          }
          if (sameas(margv[0], "G")) {
               cur->type = TRIFECTA;
               show_credits();
               btumil(usrnum, 7);
               prfmsg(usrptr->substt = ENTBET);
               break;
          }
          if (sameas(margv[0], "H")) {
               cur->type = TRIFECTA_BOX;
               show_credits();
               btumil(usrnum, 7);
               prfmsg(usrptr->substt = ENTBET);
               break;
          }
          if (sameas(margv[0], "I")) {
               cur->type = TRIFECTA_KEY;
               show_credits();
               btumil(usrnum, 7);
               prfmsg(usrptr->substt = ENTBET);
               break;
          }
          if (sameas(margv[0], "J") && set_extra_bet(cur->race)) {
               show_credits();
               if (cur->type == SUPERFECTA || cur->type == TRI_SUPER) {
                    cur->amount = 1000L;
                    if (sys.use_credits && !rtstcrd(cur->amount+sys.reserve)) {
                         prfmsg(BETWIN);
                         break;
                    }
                    btumil(usrnum, 12);
                    prfmsg(usrptr->substt = ENTHOR);
                    break;
               }
               btumil(usrnum, 7);
               prfmsg(usrptr->substt = ENTBET);
               break;
          }
          btumil(usrnum, 2);
          prfmsg(BETWIN);
          break;
     case ENTBET:
          if (margc == 0) {
               btumil(usrnum, 2);
               prfmsg(usrptr->substt = BETWIN);
               break;
          }
          if (sameas(margv[0], "X")) {
               usrptr->flags &= ~NOINJO;
               prfmsg(BETTBK, usaptr->userid, his_or_her(usaptr));
               btumil(usrnum, 150);
               send_to(TO_OTHERS);
               prf(CLEAR_SCREEN);
               list_others();
               prfmsg(usrptr->substt = TELECO);
               btupmt(usrnum, ':');
               cur->betting = 0;
               break;
          }
          cur->amount = atol(margv[0]);
          if (sys.use_credits == 1 && !rtstcrd(cur->amount+sys.reserve)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, spr("Need %s creds to bet", l2as(sys.reserve)));
               break;
          }
          if (cur->amount > sys.max_bet) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, spr("Betting Limit is: %s!", l2as(sys.max_bet)));
               break;
          }
          if (cur->amount <= 0L) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Bet cant be less than 0!");
               break;
          }
          prfmsg(usrptr->substt = ENTHOR);
          btumil(usrnum, 12);
          break;
     case ENTHOR:
          take_bet();
          break;
     case WARNIN:
          ask_again();
          break;
     case CHOOSE:
          if (margc == 0) {
               prfmsg(CHOOSE);
               break;
          }
          if (sameas(margv[0], "X")) {
               usrptr->flags &= ~NOINJO;
               cur->is_sysop = 0;
               sys.sysop_busy = 0;
               prfmsg(GONEBK, usaptr->userid);
               btumil(usrnum, 150);
               send_to(TO_OTHERS);
               prf(CLEAR_SCREEN);
               prfmsg(RIPSCR);
               list_others();
               prfmsg(usrptr->substt = TELECO);
               btupmt(usrnum, ':');
               save_system();
               break;
          }
          if (sameas(margv[0], "A")) {
               prfmsg(ENTHR1);
               outprf(usrnum);
               prfmsg(usrptr->substt = ENHRNM);
               btumil(usrnum, HORSE_NAME-1);
               break;
          }
          if (sameas(margv[0], "B")) {
               prfmsg(ENTHR1);
               outprf(usrnum);
               prfmsg(usrptr->substt = DEHRNM);
               btumil(usrnum, HORSE_NAME-1);
               break;
          }
          if (sameas(margv[0], "C")) {
               reset_scores();
               sysop_menu();
               break;
          }
          number = atol(margv[0]);
          switch (number) {
          case 1:
               sys.use_credits = abs(sys.use_credits-1);
               if (sys.use_credits) {
                    prfmsg(SYSTU1, "Y");
               }
               else {
                    prfmsg(SYSTU1, "N");
               }
               prfmsg(CHOOSE);
               break;
          case 2:
               sys.show_wins = abs(sys.show_wins-1);
               if (sys.show_wins) {
                    prfmsg(SYSTU2, "Y");
               }
               else {
                    prfmsg(SYSTU2, "N");
               }
               prfmsg(CHOOSE);
               break;
          case 3:
               prfmsg(usrptr->substt = ESYST3);
               btumil(usrnum, 10);
               break;
          case 4:
               prfmsg(usrptr->substt = ESYST4);
               btumil(usrnum, 5);
               break;
          case 5:
               prfmsg(usrptr->substt = ESYST5);
               btumil(usrnum, 10);
               break;
          case 6:
               prfmsg(usrptr->substt = ESYST6);
               btumil(usrnum, 5);
               break;
          case 7:
               prfmsg(usrptr->substt = ESYST7);
               btumil(usrnum, 10);
               break;
          case 8:
               prfmsg(usrptr->substt = ESYST8);
               btumil(usrnum, 10);
               break;
          case 9:
               prfmsg(usrptr->substt = ESYST9);
               btumil(usrnum, 5);
               break;
          case 10:
               prfmsg(usrptr->substt = ESYST0);
               btumil(usrnum, 5);
               break;
          }
          break;
     case ESYST3:
          amount = atol(margv[0]);
          if (amount < 100L || amount > 1000000L) {
               prfmsg(ESYST3);
               break;
          }
          sys.max_bet = amount;
          prfmsg(SYSTU3, l2as(amount));
          prfmsg(usrptr->substt = CHOOSE);
          btumil(usrnum, 2);
          break;
     case ESYST4:
          number = atol(margv[0]);
          if (number < 1 || number > 100) {
               prfmsg(ESYST4);
               break;
          }
          sys.max_bets = number;
          prfmsg(SYSTU4, number);
          prfmsg(usrptr->substt = CHOOSE);
          btumil(usrnum, 2);
          break;
     case ESYST5:
          amount = atol(margv[0]);
          if (amount < 1L || amount > 10000L) {
               prfmsg(ESYST5);
               break;
          }
          sys.reserve = amount;
          prfmsg(SYSTU5, l2as(amount));
          prfmsg(usrptr->substt = CHOOSE);
          btumil(usrnum, 2);
          break;
     case ESYST6:
          number = atol(margv[0]);
          if (number < 1 || number > 99) {
               prfmsg(ESYST6);
               break;
          }
          sys.house_cut = number;
          prfmsg(SYSTU6, number);
          prfmsg(usrptr->substt = CHOOSE);
          btumil(usrnum, 2);
          break;
     case ESYST7:
          amount = atol(margv[0]);
          if (amount < 500L || amount > 1000000L) {
               prfmsg(ESYST7);
               break;
          }
          sys.tax_limit = amount;
          prfmsg(SYSTU7, l2as(amount));
          prfmsg(usrptr->substt = CHOOSE);
          btumil(usrnum, 2);
          break;
     case ESYST8:
          amount = atol(margv[0]);
          if (amount < 500L || amount > 1000000L) {
               prfmsg(ESYST8);
               break;
          }
          sys.jackpot_limit = amount;
          prfmsg(SYSTU7, l2as(amount));      /* Original: shown as option 7 */
          prfmsg(usrptr->substt = CHOOSE);
          btumil(usrnum, 2);
          break;
     case ESYST9:
          number = atol(margv[0]);
          if (number < 4 || number > 15) {
               prfmsg(ESYST9);
               break;
          }
          sys.race_wait = number*60;
          prfmsg(SYSTU9, sys.race_wait/60);
          prfmsg(usrptr->substt = CHOOSE);
          btumil(usrnum, 2);
          break;
     case ESYST0:
          number = atol(margv[0]);
          if (number < 4 || number > 15) {
               prfmsg(ESYST0);
               break;
          }
          sys.day_wait = number*60;
          prfmsg(SYSTU0, sys.day_wait/60);
          prfmsg(usrptr->substt = CHOOSE);
          btumil(usrnum, 2);
          break;
     case ENHRNM:
          if (margc == 0) {
               sysop_menu();
               break;
          }
          rstrin();
          setmem(sys.new_name, HORSE_NAME, 0);
          strcpy(sys.new_name, input);
          setbtv(horse_file);
          if (qeqbtv(sys.new_name, 0)) {
               prfmsg(ENHRNM);
               break;
          }
          prfmsg(PRNHRN, sys.new_name);
          prfmsg(usrptr->substt = ENODD1);
          btumil(usrnum, 2);
          break;
     case ENODD1:
          if (margc == 0) {
               sysop_menu();
               break;
          }
          number = atol(margv[0]);
          if (number < 2) {
               prfmsg(ENODD1);
               break;
          }
          sys.new_odds = number;
          prfmsg(usrptr->substt = ENODD2);
          btumil(usrnum, 1);
          break;
     case ENODD2:
          if (margc == 0) {
               sysop_menu();
               break;
          }
          number = atol(margv[0]);
          if (number < 1) {
               prfmsg(ENODD2);
               break;
          }
          sys.new_odds_to = number;
          prfmsg(usrptr->substt = HORCOR);
          break;
     case HORCOR:
          if (sameas(margv[0], "N")) {
               prfmsg(PRNHRN, "--------------------");
               prfmsg(usrptr->substt = ENHRNM);
               btumil(usrnum, HORSE_NAME-1);
               break;
          }
          if (sameas(margv[0], "Y")) {
               setbtv(horse_file);
               amount = 0L;
               if (qeqbtv(&number, 1)) {     /* Original: any number, not 0 */
                    gabbtv(&horse, absbtv(), 1);
                    amount = horse.starts+1L;
               }
               else {
                    amount = 1L;
               }
               setmem(&horse, sizeof(struct horse), 0);
               strcpy(horse.name, sys.new_name);
               horse.number = amount;
               horse.odds = sys.new_odds;
               horse.odds_to = sys.new_odds_to;
               for (number = 0 ; number < FORMS ; number++) {
                    strcpy(horse.date[number], "0-0");
                    horse.day[number] = 0;
                    horse.race[number] = 0;
                    horse.best_time[number] = 0;
                    horse.post[number] = 0;
                    horse.quarter[number] = 0;
                    horse.three_quarters[number] = 0;
                    horse.finish[number] = 0;
                    horse.seconds[number] = 0;
                    for (i = 0 ; i < 3 ; i++) {
                         strcpy(horse.leader[number][i], "---------");
                    }
                    strcpy(horse.run_grade[number], "-");
               }
               horse.starts = 0L;
               horse.wins = 0L;
               horse.places = 0L;
               horse.shows = 0L;
               horse.fourths = 0L;
               strcpy(horse.grade, "M");
               horse.percent = 0;
               insbtv(&horse);
               number = 0;
               if (qeqbtv(&number, 1)) {
                    gabbtv(&horse, absbtv(), 1);
                    horse.starts += 1L;
                    updbtv(&horse);
               }
               else {
                    setmem(&horse, sizeof(struct horse), 0);
                    horse.starts = 1L;
                    horse.wins = 0L;
                    horse.shows = 0L;
                    horse.places = 0L;
                    horse.fourths = 0L;
                    horse.number = 0;
                    insbtv(&horse);
               }
               prfmsg(PRNHRN, "--------------------");
               prfmsg(usrptr->substt = ENHRNM);
               btumil(usrnum, HORSE_NAME-1);
               break;
          }
          prfmsg(HORCOR);
          break;
     case DEHRNM:
          if (margc == 0) {
               sysop_menu();
               break;
          }
          rstrin();
          setmem(sys.new_name, HORSE_NAME, 0);
          strcpy(sys.new_name, input);
          setbtv(horse_file);
          if (qeqbtv(sys.new_name, 0)) {
               prfmsg(usrptr->substt = DEHCOR);
               btumil(usrnum, 1);
          }
          else {
               prfmsg(DEHRNM);
          }
          break;
     case DEHCOR:
          if (margc == 0) {
               prfmsg(DEHCOR);
               break;
          }
          if (sameas(margv[0], "N")) {
               prfmsg(usrptr->substt = DEHRNM);
               btumil(usrnum, HORSE_NAME-1);
          }
          else {
               setbtv(horse_file);
               geqbtv(&horse, sys.new_name, 0);
               number = horse.number;
               setmem(grade, 2, 0);
               strcpy(grade, horse.grade);
               delbtv();
               i = 0;
               geqbtv(&horse, &i, 1);
               if (sameas(grade, "A")) {
                    i = horse.fourths;
               }
               if (sameas(grade, "B")) {
                    i = horse.shows;
               }
               if (sameas(grade, "C")) {
                    i = horse.places;
               }
               if (sameas(grade, "D")) {
                    i = horse.wins;
               }
               if (sameas(grade, "M")) {
                    i = horse.starts;
               }
               if (i != number) {            /* the last horse takes its number */
                    geqbtv(&horse, &i, 1);
                    if (sameas(horse.grade, grade)) {
                         horse.number = number;
                         updbtv(&horse);
                    }
                    else {
                         while (qnxbtv()) {
                              gabbtv(&horse, absbtv(), 1);
                              if (sameas(horse.grade, grade)) {
                                   horse.number = number;
                                   updbtv(&horse);
                                   break;
                              }
                         }
                    }
               }
               i = 0;
               geqbtv(&horse, &i, 1);
               if (sameas(grade, "A")) {
                    horse.fourths -= 1L;
               }
               if (sameas(grade, "B")) {
                    horse.shows -= 1L;
               }
               if (sameas(grade, "C")) {
                    horse.places -= 1L;
               }
               if (sameas(grade, "D")) {
                    horse.wins -= 1L;
               }
               if (sameas(grade, "M")) {
                    horse.starts -= 1L;
               }
               updbtv(&horse);
               prfmsg(usrptr->substt = DEHRNM);
               btumil(usrnum, HORSE_NAME-1);
               break;
          }
     case WATCHING:                          /* Original: DEHCOR runs into this */
          btucli(usrnum);
          clrprf();
          return 1;
     }
     if (usrptr->substt == TELECO) {
          prf(PURPLE);
     }
     outprf(usrnum);
     clrprf();
     return 1;
}

/* Save the disconnected caller's track state and notify other track users. */
void track_hangup(void)
{
     setbtv(player_file);
     setmbk(messages);
     if (players[usrnum].is_sysop == 1) {
          players[usrnum].is_sysop = 0;      /* Original: sysop_busy stays on */
     }
     if (sameas(usaptr->userid, players[usrnum].name) && qeqbtv(usaptr->userid, 0)) {
          gabbtv(NULL, absbtv(), 0);
          updbtv(&players[usrnum]);
     }
     if (usrptr->state == module_number) {
          prfmsg(GOTZAP, usaptr->userid);
          send_to(TO_OTHERS);
     }
}

/* Close the track's horse, ticket, player, system, and message files. */
void track_shutdown(void)
{
     clsbtv(horse_file);
     clsbtv(bet_file);
     clsbtv(player_file);
     clsbtv(system_file);
     clsmsg(messages);
}

/* Warn the track three minutes before post time and schedule the betting cutoff. */
void warn_bettors(void)
{
     setmbk(messages);
     prfmlt(HORTMW);
     send_to(TO_TRACK);
     rtkick(150, close_betting);
}

/* Close the betting window for the coming race. */
void close_betting(void)
{
     setmbk(messages);
     prfmlt(BETCSD);
     sys.betting_open = 0;
     send_to(TO_TRACK);
     rtkick(30, clear_windows);
}

/* Prepare callers' terminals for the next race and schedule the start. */
void clear_windows(void)
{
     setmbk(messages);
#ifdef GCWINNT
     for (othusn = 0 ; othusn < nterms ; othusn++) {
          othusp = usroff(othusn);
#else
     for (othusn = 0, othusp = user ; othusn < nterms ; othusn++, othusp++, othuap++) {
#endif
          othuap = uacoff(othusn);
          if (othusp->state == module_number && othusp->substt != TELECO && players[othusn].is_sysop != 1) {
               players[othusn].betting = 0;
               prf(CLEAR_SCREEN);
               curusr(othusn);
               list_others();
               othuap = uacoff(othusn);
               if (players[othusn].rip == 1) {
                    prfmsg(RIPSCR);
               }
               prfmsg(TELECO);
               if (othusp->substt == BETWIN || othusp->substt == ENTBET || othusp->substt == ENTHOR) {
                    prfmsg(BETCSD);
               }
               outprf(othusn);
               clrprf();
               btupmt(othusn, ':');
               othusp->substt = TELECO;
               othusp->flags &= ~NOINJO;
               /* Original: the substate was changed above, so this is always PROGBK */
               if (othusp->substt == BETWIN || othusp->substt == ENTBET || othusp->substt == ENTHOR) {
                    prfmsg(BETTBK, othuap->userid, his_or_her(othuap));
                    btumil(othusn, 150);
                    send_to(TO_OTHERS);
                    clrprf();
               }
               else {
                    prfmsg(PROGBK, othuap->userid, his_or_her(othuap));
                    btumil(othusn, 150);
                    send_to(TO_OTHERS);
                    clrprf();
               }
          }
     }
     prfmlt(POSTIM);
     send_to(TO_TRACK);
     rtkick(5, start_race);
}

/* Draw the race screen for watchers and start the recurring race update. */
void start_race(void)
{
     int i;

     setmbk(messages);
#ifdef GCWINNT
     for (othusn = 0 ; othusn < nterms ; othusn++) {
          othusp = usroff(othusn);
#else
     for (othusn = 0, othusp = user ; othusn < nterms ; othusn++, othusp++, othuap++) {
#endif
          othuap = uacoff(othusn);
          if (othusp->state == module_number && players[othusn].watch == 1 && othusp->substt == TELECO) {
               prfmsg(WATGUP, othuap->userid);
               curusr(othusn);
               send_to(TO_OTHERS);
               btupmt(othusn, 0);
               btuech(othusn, 0);
               players[othusn].watching = 1;
               btuxnf(othusn, 0, 0);
               btupbc(othusn, 0);
               othusp->flags |= NOINJO;
               othusp->substt = WATCHING;
          }
     }
     prfmlt(ENTRA1);
     send_to(TO_WATCHERS);
     for (i = 0 ; i < FIELD ; i++) {
          prfmlt(RACLUP, i+13, entries[sys.race-1][i].name, i+13, entries[sys.race-1][i].odds,
                 entries[sys.race-1][i].odds_to, i+13, 1);
          prfmlt(RACLUPR, rip_number(i*10+229), entries[sys.race-1][i].name, rip_number(i*10+229),
                 entries[sys.race-1][i].odds, entries[sys.race-1][i].odds_to, i+13, 1);
          send_to(TO_WATCHERS);
     }
     prfmlt(RACGRA, races[sys.race-1].grade);
     prfmlt(RACREC, sys.champion);
     prfmlt(RACRTI, sys.record);
     prfmlt(RACCUT, 0);
     prfmsg(ESC40M);
     send_to(TO_WATCHERS);
     show_watchers_bets();
     prfmlt(HORPST);
     send_to(TO_TRACK);
     is_led = 0;
     sys.ticks = 0;
     sys.finished = 0;
     sys.quarter_seen = 0;
     sys.three_quarters_seen = 0;
     sys.running = 1;
     for (i = 0 ; i < RACES ; i++) {         /* Original: only 10 horses run */
          entries[sys.race-1][i].position = 5;
     }
     rtkick(7, run_race);
}

/* Advance the horses, update watchers' screens, and detect race milestones. */
void run_race(void)
{
     int bright;                    /* ANSI intensity for drawing the selected horse. */
     int color;                     /* ANSI foreground color for drawing the selected horse. */
     int moves;                     /* Counter for the horse movements in one tick. */
     int lane;                      /* Lane processed in this update. */
     int steps;                     /* Columns credited to the current horse. */
     char gap[30];                  /* Temporary terminal text for race updates. */

     setmbk(messages);
     if (sys.ticks == 0) {
          races[sys.race-1].start = time(NULL);
          prfmlt(ANDOFF);
          send_to(TO_TRACK);
     }
     sys.ticks++;
     lane = sys.ticks/4;
     if (lane*4 == sys.ticks && sys.finished < 3 && sys.running == 1) {
          note_lengths();
          prfmlt(RACUPD);
          show_leaders();
          send_to(TO_TRACK);
     }
     for (moves = 0 ; moves < 7 ; moves++) {
          do {
               lane = pick(FIELD);
          } while (entries[sys.race-1][lane-1].position > FINISH_LINE+2);
          if (is_led == 0) {
               is_led = 1;
               prfmlt(FIRSTOT, lane-1, entries[sys.race-1][lane-1].name);
               send_to(TO_TRACK);
          }
          move_cursor(lane, entries[sys.race-1][lane-1].position);
          setmem(gap, sizeof(gap), 0);
          steps = speed_of(lane-1);
          steps = pick(steps);
          if (steps < 2) {
               steps = 2;
          }
          rip_erase(lane-1, entries[sys.race-1][lane-1].position-5);
          entries[sys.race-1][lane-1].position += steps;
          if (entries[sys.race-1][lane-1].position > FINISH_LINE) {
               steps -= entries[sys.race-1][lane-1].position-(FINISH_LINE+1);
               entries[sys.race-1][lane-1].position = FINISH_LINE+1;
          }
          rip_draw(lane-1, entries[sys.race-1][lane-1].position-5);
          strncpy(gap, "                 ", steps);
          bright = lane_bright(lane-1);
          color = lane_color(lane-1);
          prfmlt(MOVHOR, gap, bright, color);
          send_to(TO_WATCHERS);
          rank_horses();
          if (entries[sys.race-1][lane-1].position > ONE_QUARTER && sys.quarter_seen == 0) {
               sys.quarter_seen = 1;
               note_lengths();
               note_quarter();
               show_places();
          }
          if (entries[sys.race-1][lane-1].position > THREE_QUARTERS && sys.three_quarters_seen == 0) {
               sys.three_quarters_seen = 1;
               note_lengths();
               note_three_quarters();
               show_places();
          }
          if (entries[sys.race-1][lane-1].position > FINISH_LINE) {
               sys.finished++;
               if (sys.finished == 1) {
                    note_lengths();
                    sys.running = 0;
               }
               entries[sys.race-1][lane-1].position = 200-sys.finished;
               races[sys.race-1].seconds[lane-1] = time(NULL)-races[sys.race-1].start;
               if (sys.finished == 1) {
                    prfmlt(FIRSTF, lane-1, entries[sys.race-1][lane-1].name, races[sys.race-1].behind[lane-1],
                           races[sys.race-1].seconds[lane-1]);
                    send_to(TO_TRACK);
               }
               if (sys.finished == 2) {
                    prfmlt(SECNDF, lane-1, entries[sys.race-1][lane-1].name, races[sys.race-1].seconds[lane-1]);
                    send_to(TO_TRACK);
               }
               if (sys.finished == 3) {
                    prfmlt(THIRDF, lane-1, entries[sys.race-1][lane-1].name, races[sys.race-1].seconds[lane-1]);
                    send_to(TO_TRACK);
               }
               if (sys.finished == 4) {
                    prfmlt(FORTHF, lane-1, entries[sys.race-1][lane-1].name, races[sys.race-1].seconds[lane-1]);
                    send_to(TO_TRACK);
               }
          }
          if (sys.finished == FIELD) {
               show_places();
               send_to(TO_WATCHERS);
               rtkick(5, end_race);
               return;
          }
     }
     send_to(TO_WATCHERS);
     races[sys.race-1].time = time(NULL)-races[sys.race-1].start;
     prfmlt(RACCUT, races[sys.race-1].time);
     send_to(TO_WATCHERS);
     rtkick(1, run_race);
}

/* Record results and payouts, then arrange settlement of the outstanding tickets. */
void end_race(void)
{
     int i;

     setmbk(messages);
#ifdef GCWINNT
     for (othusn = 0 ; othusn < nterms ; othusn++) {
          othusp = usroff(othusn);
#else
     for (othusn = 0, othusp = user ; othusn < nterms ; othusn++, othusp++, othuap++) {
#endif
          othuap = uacoff(othusn);
          if (othusp->state == module_number && othusp->substt == WATCHING) {
               prfmsg(BAKTRK, othuap->userid);
               players[othusn].watching = 0;
               othusp->flags &= ~NOINJO;
               curusr(othusn);
               send_to(TO_OTHERS);
               clrprf();
               btuech(othusn, 1);
               prf(CLEAR_SCREEN);
               if (players[othusn].rip == 1) {
                    prfmsg(RIPSCR);
               }
               prfmsg(RETURN);
               list_others();
               othuap = uacoff(othusn);
               prfmsg(TELECO);
               prf(PURPLE);
               outprf(othusn);
               othusp->substt = TELECO;
               btupbc(othusn, 20);
               btupmt(othusn, ':');
          }
     }
     for (i = 0 ; i < FIELD ; i++) {
          if (races[sys.race-1].place[i] == 1 && races[sys.race-1].seconds[i] < sys.record) {
               prfmlt(RECTIM, races[sys.race-1].seconds[i], entries[sys.race-1][i].name);
               sys.record = races[sys.race-1].seconds[i];
               setmem(sys.champion, HORSE_NAME, 0);
               strcpy(sys.champion, entries[sys.race-1][i].name);
          }
     }
     prfmlt(PAYSON, sys.race);
     send_to(TO_TRACK);
     update_horses();
     figure_payoffs();
     note_times();
     sort_entries();
     save_system();
     rtkick(5, pay_next_bet);
}

/* Sort lanes by track position and assign the same place to tied horses. */
void rank_horses(void)
{
     int place;                     /* Place assigned to the current sorted lane. */
     int i, j;
     int position;                 /* first: something has been swapped        */
     int same;                     /* first: the column being swapped          */
     int last;                      /* Previous position used to detect a tie. */

     place = 1;
     for (i = 0 ; i < FIELD ; i++) {
          races[sys.race-1].position[i] = entries[sys.race-1][i].position;
     }
     position = 1;
     while (position == 1) {
          position = 0;
          for (i = 0 ; i < FIELD-1 ; i++) {
               if (races[sys.race-1].position[i] < races[sys.race-1].position[i+1]) {
                    same = races[sys.race-1].position[i];
                    races[sys.race-1].position[i] = races[sys.race-1].position[i+1];
                    races[sys.race-1].position[i+1] = same;
                    position = 1;
               }
          }
     }
     last = 0;
     for (i = 0 ; i < FIELD ; i++) {
          position = races[sys.race-1].position[i];
          same = 0;
          if (last != position) {
               for (j = 0 ; j < FIELD ; j++) {
                    if (entries[sys.race-1][j].position == position) {
                         races[sys.race-1].place[j] = place;
                         same++;
                    }
               }
          }
          place += same;
          last = position;
     }
     sys.first = 0;
     sys.second = 0;
     sys.third = 0;
     sys.fourth = 0;
     for (i = 0 ; i < FIELD ; i++) {
          if (races[sys.race-1].place[i] == 1) {
               sys.first = i;
          }
          if (races[sys.race-1].place[i] == 2) {
               sys.second = i;
          }
          if (races[sys.race-1].place[i] == 3) {
               sys.third = i;
          }
          if (races[sys.race-1].place[i] == 4) {
               sys.fourth = i;
          }
     }
}

/* Print the current finishing order on the race screen. */
void show_places(void)
{
     int i;

     for (i = 0 ; i < FIELD ; i++) {
          prfmlt(POSPRN, i+13, races[sys.race-1].place[i]);
     }
}

/* Return the ANSI intensity used for the horse in the given lane. */
int lane_bright(int lane)
{
     switch (lane) {
     case 0:
     case 1:
     case 2:
     case 3:
     case 4:
     case 5:
     case 6:
          return 0;
     case 7:
     case 8:
     case 9:
          return 1;
     }
     return 0;
}

/* Return the ANSI foreground color assigned to the lane. */
int lane_color(int lane)
{
     switch (lane) {
     case 0:
          return 4;
     case 1:
          return 2;
     case 2:
          return 6;
     case 3:
          return 1;
     case 4:
          return 5;
     case 5:
          return 3;
     case 6:
          return 7;
     case 7:
          return 0;
     case 8:
          return 4;
     case 9:
          return 2;
     }
     return 0;
}

/* Refund tickets still outstanding from before a shutdown. */
void refund_bets(void)
{
     setbtv(bet_file);
     while (alobtv(&bet, 1)) {
          delbtv();
          if (sys.use_credits) {
               crdusr(bet.name, l2as(bet.amount), 0, 0);
          }
     }
}

/* Write the singleton track state to the system database. */
void save_system(void)
{
     int number;                    /* Key of the singleton system record. */

     number = 1;
     setbtv(system_file);
     geqbtv(NULL, &number, 0);
     updbtv(&sys);
}

/* Restore the singleton track state or initialize it from the configured defaults. */
void load_system(void)
{
     int number;                    /* Key of the singleton system record. */

     number = 1;
     setbtv(system_file);
     if (!qeqbtv(&number, 0)) {
          sys.number = 1;
          sys.wagered = 0L;
          sys.paid = 0L;
          sys.max_bet = 5000L;
          sys.race_wait = 300;
          sys.day_wait = 600;
          sys.max_bets = 10;
          sys.reserve = 1000L;
          sys.use_credits = 0;
          sys.show_wins = 0;
          sys.house_cut = 50;
          sys.bets = 0;
          sys.wins = 0;
          sys.jackpot_limit = 1000000L;
          sys.jackpot = NEW_JACKPOT;
          sys.jackpot_bets = 0L;
          sys.tax_limit = 100000L;
          strcpy(sys.champion, "-------------------");
          sys.record = 999;
          insbtv(&sys);
     }
     gabbtv(&sys, absbtv(), 0);
     sys.day = 1;
     sys.race = 1;
     sys.betting_open = 1;
     sys.sysop_busy = 0;
}

/* Restore the caller's betting history or create a player record. */
void load_player(void)
{
     int i;

     setbtv(player_file);
     if (!qeqbtv(usaptr->userid, 0)) {
          setmem(&players[usrnum], sizeof(struct player), 0);
          strcpy(players[usrnum].name, usaptr->userid);
          players[usrnum].amount = 0L;
          players[usrnum].type = 0;
          players[usrnum].horse[0] = 0;
          players[usrnum].horse[1] = 0;
          players[usrnum].horse[2] = 0;
          players[usrnum].horse[3] = 0;
          players[usrnum].horse[4] = 0;
          players[usrnum].horse[5] = 0;
          players[usrnum].unused = 0;
          players[usrnum].watch = 0;
          players[usrnum].watching = 0;
          players[usrnum].returning = 0;
          players[usrnum].betting = 0;
          players[usrnum].race = 0;
          insbtv(&players[usrnum]);
     }
     gabbtv(&players[usrnum], absbtv(), 0);
     players[usrnum].returning = 0;
     for (i = 0 ; i < RACES ; i++) {
          players[usrnum].bets[i] = 0;
     }
     setbtv(bet_file);
     if (qeqbtv(usaptr->userid, 0)) {
          do {
               gabbtv(&bet, absbtv(), 0);
               players[usrnum].bets[bet.race]++;       /* Original: not race-1 */
          } while (qnxbtv());
     }
}

/* Display the introductory track text for the caller. */
void show_welcome(void)
{
     cur->page_size = usaptr->scnbrk;
     usaptr->scnbrk = 2;
     rstrxf();
     btupbc(usrnum, 0);
     btucpc(usrnum, 0);
     prfmsg(RIPSCR);
     if (cur->returning) {
          prfmsg(WELBAK);
     }
     else {
          prfmsg(TOPSCR);
          prfmsg(WELCOM);
          prfmsg(TOPRES);
     }
}

/* Flush the print buffer to a selected group of track users. */
void send_to(int who)
{
     int i;
     int sent;                      /* Number of recipients served. */

     setmbk(messages);
     if (who == TO_OTHERS_TOLD) {
          sent = 0;
          prfmsg(DISPLA, usaptr->userid, input);
     }
     if (who >= TO_OTHERS && who <= TO_OTHERS_TOLD) {
          prf(PURPLE);
     }
     if (who == TO_TRACK) {
          pmlt(PURPLE);
     }
     for (i = 0 ; i < nterms ; i++) {
          switch (who) {
          case TO_OTHERS:
               if (USR(i)->state == module_number && USR(i)->substt == TELECO && usrnum != i) {
                    outprf(i);
               }
               break;
          case TO_OTHERS_TOLD:
               if (USR(i)->state == module_number && USR(i)->substt == TELECO && usrnum != i) {
                    sent = 1;
                    outprf(i);
               }
               break;
          case TO_TRACK:
               if (USR(i)->state == module_number && USR(i)->substt == TELECO) {
                    outmlt(i);
               }
               break;
          case TO_WATCHERS:
               if (USR(i)->state == module_number && players[i].watching == 1) {
                    btucli(i);
                    outmlt(i);
               }
               break;
          }
     }
     clrmlt();
     if (who == TO_OTHERS_TOLD) {
          if (!sent) {
               prfmsg(ONYHRE);
          }
          else {
               prfmsg(MESENT);
          }
     }
}

/* List the other callers currently at the track. */
void list_others(void)
{
     int count;                     /* Number of other track callers listed. */
     int i;

     count = 0;
     setmbk(messages);
     for (i = 0 ; i < nterms ; i++) {
          if (USR(i)->state == module_number && USR(i)->substt == TELECO && usrnum != i) {
               othuap = uacoff(i);
               count++;
               if (count > 1) {
                    prfmsg(WHOHR2, othuap->userid);
               }
               else {
                    prfmsg(WHOHR1, othuap->userid);
               }
          }
     }
     if (!count) {
          prfmsg(ONYHRE);
     }
     else {
          prfmsg(PERIOD);
     }
}

/* Choose distinct eligible horses for the day's race cards. */
void make_races(void)
{
     int race;                      /* Index of the race card being filled. */
     int number;                    /* Candidate number in the card's grade. */
     long maidens, a_horses, b_horses, c_horses, d_horses; /* Available horse counts by grade. */
     int post;                      /* Starting post being filled. */
     int horse_number;              /* Candidate number carried into the entry lookup. */

     setmbk(messages);
     setbtv(horse_file);
     number = 0;
     if (!qeqbtv(&number, 1)) {
          return;
     }
     gabbtv(&horse, absbtv(), 1);
     maidens = horse.starts;
     a_horses = horse.fourths;
     b_horses = horse.shows;
     c_horses = horse.places;
     d_horses = horse.wins;
     for (race = 0 ; race < RACES ; race++) {
          setmem(&races[race], sizeof(struct race), 0);
 again:
          number = pick(5);
          switch (number) {
          case 1:
               if (horse.fourths > 10L) {
                    horse.fourths -= 10L;
                    strcpy(races[race].grade, "A");
                    races[race].horses = a_horses;
                    break;
               }
               goto again;
          case 2:
               if (horse.shows > 10L) {
                    horse.shows -= 10L;
                    strcpy(races[race].grade, "B");
                    races[race].horses = b_horses;
                    break;
               }
               goto again;
          case 3:
               if (horse.places > 10L) {
                    horse.places -= 10L;
                    strcpy(races[race].grade, "C");
                    races[race].horses = c_horses;
                    break;
               }
               goto again;
          case 4:
               if (horse.wins > 10L) {
                    horse.wins -= 10L;
                    strcpy(races[race].grade, "D");
                    races[race].horses = d_horses;
                    break;
               }
               goto again;
          case 5:
               if (horse.starts > 10L) {
                    horse.fourths -= 10L;                   /* Original: not starts */
                    strcpy(races[race].grade, "M");
                    races[race].horses = maidens;
                    break;
               }
               goto again;
          }
     }
     for (number = 0 ; number < RACES*FIELD ; number++) {
          entered[number] = 0L;
     }
     for (race = 0 ; race < RACES ; race++) {
          for (post = 0 ; post < FIELD ; post++) {
 another:
               horse_number = pick(races[race].horses);
               if (is_entered((long)horse_number, race)) {
                    goto another;
               }
               setbtv(horse_file);
               if (!qeqbtv(&horse_number, 1)) {
                    goto another;
               }
               gabbtv(&horse, absbtv(), 1);
               while (!sameas(horse.grade, races[race].grade)) {
                    if (!qnxbtv()) {
                         goto another;
                    }
                    gabbtv(&horse, absbtv(), 1);
               }
               setmem(&entries[race][post], sizeof(struct entry), 0);
               strcpy(entries[race][post].name, horse.name);
               entries[race][post].number = horse.number;
               entries[race][post].odds = horse.odds;
               entries[race][post].odds_to = horse.odds_to;
               entries[race][post].position = 5;
               entries[race][post].first_odds = horse.odds;
               entries[race][post].first_odds_to = horse.odds_to;
               entries[race][post].chance = chance_of(horse.odds, horse.odds_to);
               entries[race][post].starts = horse.starts;
               entries[race][post].wins = horse.wins;
               entries[race][post].places = horse.places;
               entries[race][post].shows = horse.shows;
               entries[race][post].fourths = horse.fourths;
               entries[race][post].percent = horse.percent;
               entries[race][post].post = post;
               note_entry(race, post, (long)horse.number);
          }
          races[race].is_changed = 0;
     }
}

/* Record the grade-qualified horse number in the day's entry list. */
void note_entry(int race, int post, long number)
{
     if (sameas(races[race].grade, "A")) {
          number += 100000L;
     }
     if (sameas(races[race].grade, "B")) {
          number += 200000L;
     }
     if (sameas(races[race].grade, "C")) {
          number += 300000L;
     }
     if (sameas(races[race].grade, "D")) {
          number += 400000L;
     }
     if (sameas(races[race].grade, "M")) {
          number += 500000L;
     }
     entered[race*FIELD+post] = number;
}

/* Display the track accounts and the horse counts for the sysop menu. */
void sysop_menu(void)
{
     int number;                    /* Key of the record holding the grade counts. */

     prfmsg(SYSOP1);
     outprf(usrnum);
     prfmsg(SYSTA1, sys.bets);
     prfmsg(SYSTA2, sys.wins);
     prfmsg(SYSTA3, l2as(sys.wagered));
     prfmsg(SYSTA4, l2as(sys.paid));
     prfmsg(SYSTA5, l2as(sys.jackpot_bets));
     prfmsg(SYSTA6, l2as(sys.jackpot));
     outprf(usrnum);
     setbtv(horse_file);
     number = 0;
     if (qeqbtv(&number, 1)) {
          gabbtv(&horse, absbtv(), 1);
     }
     else {
          setmem(&horse, sizeof(struct horse), 0);
          horse.starts = 0L;
          horse.wins = 0L;
          horse.shows = 0L;
          horse.places = 0L;
          horse.fourths = 0L;
          horse.number = 0;
          insbtv(&horse);
     }
     prfmsg(HORSE1, horse.fourths);
     prfmsg(HORSE2, horse.shows);
     prfmsg(HORSE3, horse.places);
     prfmsg(HORSE4, horse.wins);
     prfmsg(HORSE5, horse.starts);
     prfmsg(HORSE6, horse.fourths+horse.shows+horse.places+horse.wins+horse.starts);
     setbtv(player_file);
     if (qhibtv(2)) {
          gabbtv(&player, absbtv(), 2);
          prfmsg(SYSTA7, player.name);
          prfmsg(SYSTA8, l2as(player.won));
     }
     outprf(usrnum);
     if (sys.use_credits) {
          prfmsg(SYSTU1, "Y");
     }
     else {
          prfmsg(SYSTU1, "N");
     }
     if (sys.show_wins) {
          prfmsg(SYSTU2, "Y");
     }
     else {
          prfmsg(SYSTU2, "N");
     }
     prfmsg(SYSTU3, l2as(sys.max_bet));
     prfmsg(SYSTU4, sys.max_bets);
     prfmsg(SYSTU5, l2as(sys.reserve));
     prfmsg(SYSTU6, sys.house_cut);
     prfmsg(SYSTU7, l2as(sys.tax_limit));
     prfmsg(SYSTU8, l2as(sys.jackpot_limit));
     prfmsg(SYSTU9, sys.race_wait/60);
     prfmsg(SYSTU0, sys.day_wait/60);
     btumil(usrnum, 2);
     btupmt(usrnum, 0);
     prfmsg(usrptr->substt = CHOOSE);
}

/* Emit an ANSI cursor position for the specified row and column. */
void move_cursor(int row, int column)
{
     prfmlt(GOXY, row, column);
}

/* Draw a random number from 1 through count. */
int pick(int count)
{
     return random(count)+1;
}

/* Print the horses entered in the selected race. */
void show_entries(int race)
{
     int i;

     race--;
     prfmsg(SHOTOP, race+1, races[race].grade);
     for (i = 0 ; i < FIELD ; i++) {
          prfmsg(SHOSTU, i, entries[race][i].name, entries[race][i].odds, entries[race][i].odds_to,
                 spr("%ld", entries[race][i].starts), spr("%ld", entries[race][i].wins),
                 spr("%ld", entries[race][i].places), spr("%ld", entries[race][i].shows));
          prfmsg(SHOSTU2, spr("%ld", entries[race][i].fourths), entries[race][i].percent);
     }
     prfmsg(BLANKL);
     if (sys.race-1 == race) {
          prfmsg(TYPEQU);
     }
}

/* Print the selected race's finishing order and time. */
void show_results(int race)
{
     int seconds;                   /* Race time shown with the results. */
     int i;

     race--;
     prfmsg(WINTOP, race+1, races[race].grade);
     for (i = 0 ; i < FIELD ; i++) {
          seconds = entries[race][i].position;
          prfmsg(WINSTU, i+1, entries[race][i].post, entries[race][i].name, entries[race][i].odds,
                 entries[race][i].odds_to, seconds, entries[race][i].bets);
     }
     prfmsg(BLANKL);
}

/* Check the day's entry list for a horse qualified by the selected race grade. */
int is_entered(long number, int race)
{
     int i;

     if (sameas(races[race].grade, "A")) {
          number += 100000L;
     }
     if (sameas(races[race].grade, "B")) {
          number += 200000L;
     }
     if (sameas(races[race].grade, "C")) {
          number += 300000L;
     }
     if (sameas(races[race].grade, "D")) {
          number += 400000L;
     }
     if (sameas(races[race].grade, "M")) {
          number += 500000L;
     }
     for (i = 0 ; i < RACES*FIELD ; i++) {
          if (entered[i] == number) {
               return 1;
          }
     }
     return 0;
}

/* Print a race program with the form of each entrant. */
void show_program(int race)
{
     int i;

     race--;
     for (i = 0 ; i < FIELD ; i++) {
          prfmsg(DISPRO, i+5, entries[race][i].name);
     }
     outprf(usrnum);
     prfmsg(GRAPRO, races[race].grade);
}

/* Print a horse's past performances in the text race program. */
void show_horse(int post)
{
     int i;
     int place;                     /* Past finishing position used for the program row. */
     char blank[10];                /* Padding for missing form. */

     setbtv(horse_file);
     if (!qeqbtv(entries[cur->race-1][post].name, 0)) {
          return;
     }
     gabbtv(&horse, absbtv(), 0);
     prfmsg(PRONAM, horse.name);
     prfmsg(PROGRD, horse.grade);
     prfmsg(PROINR, l2as(horse.starts));
     prfmsg(PROWIN, l2as(horse.wins));
     prfmsg(PROPLA, l2as(horse.places));
     prfmsg(PROSHO, l2as(horse.shows));
     prfmsg(PROFOR, l2as(horse.fourths));
     prfmsg(PROODD, entries[cur->race-1][post].odds, entries[cur->race-1][post].odds_to);
     outprf(usrnum);
     for (i = 0 ; i < FORMS ; i++) {
          prfmsg(PRODAT, i+19, horse.date[i]);
          prfmsg(PROSET, i+19, horse.day[i]);
          prfmsg(PRORCA, i+19, horse.race[i]);
          setmem(blank, sizeof(blank), 0);
          prfmsg(PROWNT, i+19, horse.best_time[i]);
          prfmsg(PROPST, i+19, horse.post[i]);
          outprf(usrnum);
          place = horse.quarter[i];
          if (place > 99) {
               place /= 100;
               prfmsg(PRO181, i+19, place, horse.quarter[i]-place*100);
          }
          else {
               prfmsg(PRO182, i+19, place);
          }
          place = horse.three_quarters[i];
          if (place > 99) {
               place /= 100;
               prfmsg(PROSR1, i+19, place, horse.three_quarters[i]-place*100);
          }
          else {
               prfmsg(PROSR2, i+19, place);
          }
          place = horse.finish[i];
          if (place > 99) {
               place /= 100;
               prfmsg(PROFN1, i+19, place, horse.finish[i]-place*100);
          }
          else {
               prfmsg(PROFN2, i+19, place);
          }
          prfmsg(PROGRA, i+19, horse.run_grade[i]);
          outprf(usrnum);
          prfmsg(PROACT, i+19, horse.seconds[i]);
          prfmsg(PROFRS, i+19, horse.leader[i][0]);
          prfmsg(PROSEN, i+19, horse.leader[i][1]);
          prfmsg(PROTRD, i+19, horse.leader[i][2]);
          outprf(usrnum);
     }
}

/* Compute the gaps used in the running positions and past-performance records. */
void note_lengths(void)
{
     int i;
     int first, second;             /* Leading lane and the lane immediately behind it. */

     first = -1;
     second = -1;
     for (i = 0 ; i < FIELD ; i++) {
          if (races[sys.race-1].place[i] == 1) {
               first = i;
          }
          if (races[sys.race-1].place[i] == 2) {
               second = i;
          }
     }
     for (i = 0 ; i < FIELD ; i++) {
          if (i == first) {
               if (second != -1) {
                    races[sys.race-1].behind[first] =
                        (entries[sys.race-1][i].position-entries[sys.race-1][second].position)/4+1;
               }
               else {
                    races[sys.race-1].behind[first] = 0;
               }
          }
          else {
               races[sys.race-1].behind[i] =
                   (entries[sys.race-1][first].position-entries[sys.race-1][i].position)/4+1;
          }
     }
}

/* Record each horse's position and distance behind at the first checkpoint. */
void note_quarter(void)
{
     int i;

     for (i = 0 ; i < FIELD ; i++) {
          races[sys.race-1].quarter[i] = races[sys.race-1].place[i]*100+races[sys.race-1].behind[i];
     }
}

/* Record each horse's position and distance behind at the second checkpoint. */
void note_three_quarters(void)
{
     int i;

     for (i = 0 ; i < FIELD ; i++) {
          races[sys.race-1].three_quarters[i] = races[sys.race-1].place[i]*100+races[sys.race-1].behind[i];
     }
}

/* Record the finish in the horses' form histories and adjust their grades and odds. */
void update_horses(void)
{
     int number;                    /* Key of the horse being updated. */
     int best;                      /* Best time retained in the horse's recent form. */
     int first, second, third, fourth; /* Lanes of the first four finishers. */
     long a_horses, b_horses, c_horses, d_horses, maidens; /* Horse counts for each grade. */
     int last_number;               /* Last record number in the grade being updated. */
     int is_missing;                /* Whether a lookup failed while updating the grade. */
     char grade[2];                 /* Grade assigned after reviewing the result. */
     long percent;                  /* Performance percentage used for grading. */
     char date[9];                  /* Full date text before shortening for a form row. */
     char short_date[6];            /* Date stored in the new form row. */
     int old_number;                /* Horse key before reassignment. */
     int i;
     int race;                      /* Index of the race being recorded. */

     setmbk(messages);
     setbtv(horse_file);
     number = 0;
     geqbtv(&horse, &number, 1);
     a_horses = horse.fourths;
     b_horses = horse.shows;
     c_horses = horse.places;
     d_horses = horse.wins;
     maidens = horse.starts;
     race = sys.race;
     race--;
     setmem(date, sizeof(date), 0);
     strcpy(date, ncdate(today()));
     setmem(short_date, sizeof(short_date), 0);
     strncpy(short_date, date, 5);
     best = 999;
     for (number = 0 ; number < FIELD ; number++) {
          if (races[race].seconds[number] < best) {
               best = races[race].seconds[number];
          }
          if (races[race].place[number] == 1) {
               first = number;
          }
          if (races[race].place[number] == 2) {
               second = number;
          }
          if (races[race].place[number] == 3) {
               third = number;
          }
          if (races[race].place[number] == 4) {
               fourth = number;
          }
     }
     for (number = 0 ; number < FIELD ; number++) {
          if (!qeqbtv(entries[race][number].name, 0)) {
               continue;
          }
          gabbtv(&horse, absbtv(), 0);
          for (i = FORMS-1 ; i > 0 ; i--) {
               strcpy(horse.date[i], horse.date[i-1]);
               horse.day[i] = horse.day[i-1];
               horse.race[i] = horse.race[i-1];
               horse.best_time[i] = horse.best_time[i-1];
               horse.post[i] = horse.post[i-1];
               horse.quarter[i] = horse.quarter[i-1];
               horse.three_quarters[i] = horse.three_quarters[i-1];
               horse.finish[i] = horse.finish[i-1];
               horse.seconds[i] = horse.seconds[i-1];
               strcpy(horse.run_grade[i], horse.run_grade[i-1]);
               strcpy(horse.leader[i][0], horse.leader[i-1][0]);
               strcpy(horse.leader[i][1], horse.leader[i-1][1]);
               strcpy(horse.leader[i][2], horse.leader[i-1][2]);
          }
          setmem(horse.date[0], sizeof(horse.date[0]), 0);
          strcpy(horse.date[0], short_date);
          horse.day[0] = sys.day;
          horse.race[0] = sys.race;
          horse.best_time[0] = best;
          horse.post[0] = number;
          horse.quarter[0] = races[race].quarter[number];
          horse.three_quarters[0] = races[race].three_quarters[number];
          horse.finish[0] = races[race].place[number]*100;
          horse.finish[0] += races[race].behind[number];
          horse.seconds[0] = races[race].seconds[number];
          setmem(horse.leader[0][0], sizeof(horse.leader[0][0]), 0);
          setmem(horse.leader[0][1], sizeof(horse.leader[0][1]), 0);
          setmem(horse.leader[0][2], sizeof(horse.leader[0][2]), 0);
          if (first != number) {
               strncpy(horse.leader[0][0], entries[race][first].name, 9);
          }
          else {
               strncpy(horse.leader[0][0], entries[race][second].name, 9);
          }
          if (first != number && second != number) {
               strncpy(horse.leader[0][1], entries[race][second].name, 9);
          }
          else {
               strncpy(horse.leader[0][1], entries[race][third].name, 9);
          }
          if (first != number && second != number && third != number) {
               strncpy(horse.leader[0][2], entries[race][third].name, 9);
          }
          else {
               strncpy(horse.leader[0][2], entries[race][fourth].name, 9);
          }
          setmem(horse.run_grade[0], sizeof(horse.run_grade[0]), 0);
          strcpy(horse.run_grade[0], horse.grade);
          horse.starts += 1L;
          if (first == number) {
               horse.wins += 1L;
          }
          if (second == number) {
               horse.places += 1L;
          }
          if (third == number) {
               horse.shows += 1L;
          }
          if (fourth == number) {
               horse.fourths += 1L;
          }
          percent = 100L*(horse.wins+horse.places+horse.shows+horse.fourths)/horse.starts;
          horse.percent = percent;
          setmem(grade, sizeof(grade), 0);
          strcpy(grade, horse.grade);
          last_number = 0;
          old_number = 0;
          if (first == number) {             /* the winner moves up            */
               switch (horse.grade[0]) {
               case 'A':
                    strcpy(horse.grade, "A");
                    break;
               case 'B':
                    b_horses -= 1L;
                    a_horses += 1L;
                    old_number = horse.number;
                    last_number = b_horses+1;
                    horse.number = a_horses;
                    strcpy(horse.grade, "A");
                    break;
               case 'C':
                    c_horses -= 1L;
                    b_horses += 1L;
                    old_number = horse.number;
                    last_number = c_horses+1;
                    horse.number = b_horses;
                    strcpy(horse.grade, "B");
                    break;
               case 'D':
                    d_horses -= 1L;
                    c_horses += 1L;
                    old_number = horse.number;
                    last_number = d_horses+1;
                    horse.number = c_horses;
                    strcpy(horse.grade, "C");
                    break;
               case 'M':
                    maidens -= 1L;
                    d_horses += 1L;
                    old_number = horse.number;
                    last_number = maidens+1;
                    horse.number = d_horses;
                    strcpy(horse.grade, "D");
                    break;
               }
          }
          else {
               if (is_fading() == 1) {
                    switch (horse.grade[0]) {
                    case 'A':
                         a_horses -= 1L;
                         b_horses += 1L;
                         old_number = horse.number;
                         last_number = a_horses+1;
                         horse.number = b_horses;
                         strcpy(horse.grade, "B");
                         break;
                    case 'B':
                         b_horses -= 1L;
                         c_horses += 1L;
                         old_number = horse.number;
                         last_number = b_horses+1;
                         horse.number = c_horses;
                         strcpy(horse.grade, "C");
                         break;
                    case 'C':
                         c_horses -= 1L;
                         d_horses += 1L;
                         old_number = horse.number;
                         last_number = c_horses+1;
                         horse.number = d_horses;
                         strcpy(horse.grade, "D");
                         break;
                    case 'D':
                         strcpy(horse.grade, "D");
                         break;
                    case 'M':
                         strcpy(horse.grade, "M");
                         break;
                    }
               }
               else {
                    if (sameas(horse.grade, "M") && horse.starts >= 5L) {
                         maidens -= 1L;
                         d_horses += 1L;
                         old_number = horse.number;
                         last_number = maidens+1;
                         horse.number = d_horses;
                         strcpy(horse.grade, "D");
                    }
               }
          }
          updbtv(&horse);
          is_missing = 0;
          if (old_number != 0 && old_number != last_number) {    /* close the gap */
               if (qeqbtv(&last_number, 1)) {
                    gabbtv(&horse, absbtv(), 1);
                    while (!sameas(horse.grade, grade)) {
                         if (!qnxbtv()) {
                              is_missing = 1;
                              break;
                         }
                         gabbtv(&horse, absbtv(), 1);
                    }
               }
               else {
                    is_missing = 1;
               }
               if (is_missing == 0) {
                    horse.number = old_number;
                    setbtv(horse_file);
                    updbtv(&horse);
               }
          }
     }
     number = 0;
     setbtv(horse_file);
     geqbtv(&horse, &number, 1);
     horse.starts = maidens;
     horse.wins = d_horses;
     horse.places = c_horses;
     horse.shows = b_horses;
     horse.fourths = a_horses;
     updbtv(&horse);
}

/* Check the last three runs for weak results in the horse's current grade. */
int is_fading(void)
{
     int one, two, three;          /* Original: not set for an empty race      */

     if (horse.finish[0]) {
          one = horse.finish[0]/100;
     }
     if (horse.finish[1]) {
          two = horse.finish[1]/100;
     }
     if (horse.finish[2]) {
          three = horse.finish[2]/100;
     }
     if (sameas(horse.run_grade[2], horse.run_grade[1]) && sameas(&races[sys.race-1].grade[0], horse.run_grade[1])
         && one > 3 && two > 3 && three > 3 && one != 0 && two != 0 && three != 0) {
          return 1;
     }
     return 0;
}

/* Display the selected betting window's entrants and odds. */
void show_board(int race)
{
     int i;

     setmbk(messages);
     if (!cur->rip) {
          for (i = 0 ; i < FIELD ; i++) {
               prfmsg(BETDIS, i+8, entries[race][i].name, i+8, entries[race][i].odds, entries[race][i].odds_to);
          }
     }
     else {
          prfmsg(BETDISR, entries[race][0].name, entries[race][1].name, entries[race][2].name,
                 entries[race][3].name, entries[race][4].name, entries[race][5].name, entries[race][6].name,
                 entries[race][7].name, entries[race][8].name, entries[race][9].name);
          prfmsg(BETDISO, entries[race][0].odds, entries[race][0].odds_to,
                 entries[race][1].odds, entries[race][1].odds_to, entries[race][2].odds, entries[race][2].odds_to,
                 entries[race][3].odds, entries[race][3].odds_to, entries[race][4].odds, entries[race][4].odds_to,
                 entries[race][5].odds, entries[race][5].odds_to, entries[race][6].odds, entries[race][6].odds_to,
                 entries[race][7].odds, entries[race][7].odds_to, entries[race][8].odds, entries[race][8].odds_to,
                 entries[race][9].odds, entries[race][9].odds_to);
     }
}

/* Display projected payoffs for pairs of horses in a race. */
void show_quinielas(int race)
{
     int i, j;
     long pays;                     /* Projected payoff for the current horse pair. */

     setmbk(messages);
     prfmlt(CLRQUI);
     for (i = 0 ; i < FIELD ; i++) {
          for (j = 0 ; j < FIELD ; j++) {
               if (i == j) {
                    prfmlt(DISQU2, j+7, i*3+45);
                    prfmlt(DISQU2R, rip_number(i*32+314), rip_number(j*14+77));
               }
               else {
                    pays = 0L;
                    pays = entries[race][i].odds*100/entries[race][i].odds_to;
                    pays = pays*(entries[race][j].odds*100/entries[race][j].odds_to);
                    pays = pays/3L;
                    pays = pays/300L;
                    pays *= 2;
                    pays = pays/8L;
                    pays += 30L;
                    pays = pays-pays*(long)sys.house_cut/100L;
                    pays = pays/10L;
                    if (pays > 99L) {
                         pays = 99L;
                    }
                    prfmlt(DISQUI, j+7, i*3+45, pays);
                    prfmlt(DISQUIR, rip_number(i*32+314), rip_number(j*14+77), pays);
               }
          }
     }
}

/* Validate that the selections on a ticket refer to legal post positions. */
int in_range(int count)
{
     switch (count) {              /* Original: only the first one is checked  */
     case 6:
          if (cur->horse[5] < 0 && cur->horse[5] > FIELD-1) {
               return 0;
          }
     case 5:
          if (cur->horse[4] < 0 && cur->horse[4] > FIELD-1) {
               return 0;
          }
     case 4:
          if (cur->horse[3] < 0 && cur->horse[3] > FIELD-1) {
               return 0;
          }
     case 3:
          if (cur->horse[2] < 0 && cur->horse[2] > FIELD-1) {
               return 0;
          }
     case 2:
          if (cur->horse[1] < 0 && cur->horse[1] > FIELD-1) {
               return 0;
          }
     case 1:
          if (cur->horse[0] > -1 && cur->horse[0] < FIELD) {
               return 1;
          }
     }
     return 0;
}

/* Display the caller's available betting credits. */
void show_credits(void)
{
     long credits;                  /* Credit balance reported to the bettor. */

     credits = usaptr->creds;
     if (!sys.use_credits) {
          credits = 999999L;
     }
     prfmsg(CRDAVL, l2as(credits));
}

/* Reject repeated horse selections where each must be distinct. */
int no_duplicates(int count)
{
     int i, j;

     for (i = 0 ; i < count ; i++) {
          for (j = i+1 ; j < count ; j++) {
               if (sameas(margv[i], margv[j])) {
                    return 0;
               }
          }
     }
     return 1;
}

/* Check that each pair of picks contains two different horses. */
int pairs_differ(void)
{
     if (cur->horse[0] == cur->horse[1]) {
          return 0;
     }
     if (cur->horse[2] == cur->horse[3]) {
          return 0;
     }
     return 1;
}

/* Check that each group of three picks contains distinct horses. */
int triples_differ(void)
{
     if (cur->horse[0] == cur->horse[1] || cur->horse[1] == cur->horse[2] || cur->horse[0] == cur->horse[2]) {
          return 0;
     }
     if (cur->horse[3] == cur->horse[4] || cur->horse[4] == cur->horse[5] || cur->horse[3] == cur->horse[5]) {
          return 0;
     }
     return 1;
}

/* Describe the special wager offered for the selected race. */
void show_extra_bet(int race)
{
     switch (race) {
     case 1:
          prfmsg(BEXTRA, "Daily Dbl ");
          break;
     case 3:
     case 6:
     case 12:
          prfmsg(BEXTRA, "Quin Dbl  ");
          break;
     case 5:
     case 10:
     case 14:
          prfmsg(BEXTRA, "Superfecta");
          break;
     case 8:
          prfmsg(BEXTRA, "Tri-Super ");
          break;
     case 2:
     case 4:
     case 7:
     case 9:
     case 11:
     case 13:
          prfmsg(NEXTRA);
          break;
     }
}

/* Select the special ticket type for the given race. */
int set_extra_bet(int race)
{
     switch (race) {
     case 1:
          cur->type = DAILY_DOUBLE;
          break;
     case 3:
     case 6:
     case 12:
          cur->type = QUINIELA_DOUBLE;
          break;
     case 5:
     case 10:
     case 14:
          cur->type = SUPERFECTA;
          break;
     case 8:
          cur->type = TRI_SUPER;
          break;
     case 2:
     case 4:
     case 7:
     case 9:
     case 11:
     case 13:
          return 0;
     }
     return 1;
}

/* payoff[][] for a bet of 10 credits:
 *    [0][0-2]  the first horse to win, place, show        [3][0]  perfecta          [4][0]  quiniela
 *    [1][1-2]  the second horse to place, show            [3][1]  trifecta          [4][1]  superfecta
 *    [2][2]    the third horse to show                    [3][2]  daily double      [4][2]  quiniela double
 * [4][3] and [4][4] hold parts of a sum. */
#define pays_of(row)     (entries[race][row].odds*100/entries[race][row].odds_to)

/* Fill the payoff table from the results and race odds. */
void figure_payoffs(void)
{
     int race;                      /* Race index for the payout table. */
     int i, j;
     int high, middle, low, lowest; /* Ordered values used to compute the payout. */

     race = sys.race-1;
     for (i = 0 ; i < PLACES ; i++) {
          for (j = 0 ; j < 5 ; j++) {
               payoff[i][j] = 0L;
          }
     }
     high = pick(20)+90;
     middle = pick(30)+85;
     low = pick(40)+80;
     lowest = pick(50)+75;

     payoff[0][0] = pays_of(sys.first);
     payoff[0][0] = payoff[0][0]*high;
     payoff[0][0] = payoff[0][0]/1000L;
     if (payoff[0][0] < 11L) {
          payoff[0][0] = 11L;
     }
     payoff[0][1] = pays_of(sys.first);
     payoff[0][1] = payoff[0][1]*middle;
     payoff[0][1] = payoff[0][1]/2300L;
     if (payoff[0][1] < 11L) {
          payoff[0][1] = 11L;
     }
     payoff[0][2] = pays_of(sys.first);
     payoff[0][2] = payoff[0][2]*low;
     payoff[0][2] = payoff[0][2]/3500L;
     if (payoff[0][2] < 11L) {
          payoff[0][2] = 11L;
     }
     payoff[1][1] = pays_of(sys.second);
     payoff[1][1] = payoff[1][1]*low;
     payoff[1][1] = payoff[1][1]/2300L;
     if (payoff[1][1] < 11L) {
          payoff[1][1] = 11L;
     }
     payoff[1][2] = pays_of(sys.second);
     payoff[1][2] = payoff[1][2]*middle;
     payoff[1][2] = payoff[1][2]/3500L;
     if (payoff[1][2] < 11L) {
          payoff[1][2] = 11L;
     }
     payoff[2][2] = pays_of(sys.third);
     payoff[2][2] = payoff[2][2]*high;
     payoff[2][2] = payoff[2][2]/3500L;
     if (payoff[2][2] < 11L) {
          payoff[2][2] = 11L;
     }

     payoff[3][0] = pays_of(sys.first);
     payoff[3][0] = payoff[3][0]*pays_of(sys.second);
     payoff[3][0] = payoff[3][0]/3L;
     payoff[3][0] = payoff[3][0]*low;
     payoff[3][0] = payoff[3][0]/20000L;
     payoff[3][0] *= 2;
     payoff[3][0] /= 8L;
     payoff[3][0] += 50L;
     payoff[3][0] = payoff[3][0]-payoff[3][0]*sys.house_cut/100L;

     payoff[4][0] = pays_of(sys.first);
     payoff[4][0] = payoff[4][0]*pays_of(sys.second);
     payoff[4][0] = payoff[4][0]/3L;
     payoff[4][0] = payoff[4][0]*lowest;
     payoff[4][0] = payoff[4][0]/30000L;
     payoff[4][0] *= 2;
     payoff[4][0] /= 8L;
     payoff[4][0] += 30L;
     payoff[4][0] = payoff[4][0]-payoff[4][0]*sys.house_cut/100L;

     payoff[3][1] = entries[race][sys.first].odds*10/entries[race][sys.first].odds_to;
     payoff[3][1] = payoff[3][1]*(entries[race][sys.second].odds*10/entries[race][sys.second].odds_to);
     payoff[3][1] = payoff[3][1]*(entries[race][sys.third].odds*10/entries[race][sys.third].odds_to);
     payoff[3][1] = payoff[3][1]*lowest;
     payoff[3][1] = payoff[3][1]/1500L;
     payoff[3][1] *= 4;
     payoff[3][1] = payoff[3][1]/5L;
     payoff[3][1] = payoff[3][1]/9L;
     payoff[3][1] = payoff[3][1]-payoff[3][1]*sys.house_cut/100L;

     payoff[4][1] = pays_of(sys.first);
     payoff[4][1] = payoff[4][1]*pays_of(sys.second);
     payoff[4][1] = payoff[4][1]*lowest;
     payoff[4][1] = payoff[4][1]/1000L;
     payoff[4][4] = payoff[4][4]*pays_of(sys.third);     /* Original: starts at 0 */
     payoff[4][4] = payoff[4][4]*pays_of(sys.fourth);
     payoff[4][4] = payoff[4][4]*lowest;
     payoff[4][4] = payoff[4][4]/1000L;
     payoff[4][1] += payoff[4][4];
     payoff[4][1] *= 2;
     payoff[4][1] = payoff[4][1]-payoff[4][1]*sys.house_cut/100L;

     if (sys.race > 1) {           /* Original: horses of this race, not of the last one */
          payoff[3][2] = pays_of(0);
          payoff[3][2] = payoff[3][2]*pays_of(sys.second);
          payoff[3][2] = payoff[3][2]/3L;
          payoff[3][2] = payoff[3][2]*middle;
          payoff[3][2] = payoff[3][2]/20000L;
          payoff[3][2] *= 2;
          payoff[3][2] /= 8L;
          payoff[3][2] += 50L;
          payoff[3][2] = payoff[3][2]-payoff[3][2]*sys.house_cut/100L;

          payoff[4][2] = pays_of(0);
          payoff[4][2] = payoff[4][2]*pays_of(1);
          payoff[4][2] = payoff[4][2]/3L;
          payoff[4][2] = payoff[4][2]*low;
          payoff[4][2] = payoff[4][2]/30000L;
          payoff[4][2] *= 2;
          payoff[4][2] /= 8L;
          payoff[4][2] += 30L;
          payoff[4][2] = payoff[4][2]-payoff[4][2]*sys.house_cut/100L;
          payoff[4][3] = pays_of(0);
          payoff[4][3] = payoff[4][3]*pays_of(1);
          payoff[4][3] = payoff[4][3]/3L;
          payoff[4][3] = payoff[4][3]*middle;
          payoff[4][3] = payoff[4][3]/30000L;
          payoff[4][3] *= 2;
          payoff[4][3] /= 8L;
          payoff[4][3] += 30L;
          payoff[4][3] = payoff[4][3]-payoff[4][3]*sys.house_cut/100L;
          payoff[4][2] += payoff[4][3];
     }
}

/* Reorder the current race's entries by finish for reporting and payoff calculations. */
void sort_entries(void)
{
     int swapped;                   /* Whether the latest pass reordered any entries. */
     int i;
     int race;                      /* Race card being sorted. */

     race = sys.race;
     race--;
     swapped = 1;
     while (swapped == 1) {
          swapped = 0;
          for (i = 0 ; i < FIELD-1 ; i++) {
               if (races[race].place[i] > races[race].place[i+1]) {
                    swapped = 1;
                    memcpy(&entries[SCRATCH][0], &entries[race][i], sizeof(struct entry));
                    memcpy(&entries[race][i], &entries[race][i+1], sizeof(struct entry));
                    memcpy(&entries[race][i+1], &entries[SCRATCH][0], sizeof(struct entry));
                    races[SCRATCH].place[0] = races[race].place[i];
                    races[race].place[i] = races[race].place[i+1];
                    races[race].place[i+1] = races[SCRATCH].place[0];
               }
          }
     }
}

/* Store finishing times and original lanes on the sorted entries. */
void note_times(void)
{
     int i;

     for (i = 0 ; i < FIELD ; i++) {
          entries[sys.race-1][i].position = races[sys.race-1].seconds[i];
          entries[sys.race-1][i].first_odds = i;
     }
}

/* Display the most recent race's payout per credit wagered. */
void show_payoffs(void)
{
     int win, win_tenth, place1, place1_tenth, show1, show1_tenth; /* Whole-credit and fractional parts of the first payout row. */
     int place2, place2_tenth, show2, show2_tenth, show3, show3_tenth; /* Whole-credit and fractional payouts for other placings. */
     int trifecta, trifecta_tenth, perfecta, perfecta_tenth; /* Whole-credit and fractional payouts for ordered combinations. */
     int quiniela, quiniela_tenth;  /* Whole-credit and fractional payouts for the quiniela. */
     int daily, daily_tenth, quin_double, quin_double_tenth; /* Whole-credit and fractional payouts for the two-race wagers. */
     int race;                      /* Index of the race being reported. */

     race = sys.race-2;
     win = payoff[0][0]/10L;
     win_tenth = payoff[0][0]-win*10;
     place1 = payoff[0][1]/10L;
     place1_tenth = payoff[0][1]-place1*10;
     show1 = payoff[0][2]/10L;
     show1_tenth = payoff[0][2]-show1*10;
     place2 = payoff[1][1]/10L;
     place2_tenth = payoff[1][1]-place2*10;
     show2 = payoff[1][2]/10L;
     show2_tenth = payoff[1][2]-show2*10;
     show3 = payoff[2][2]/10L;
     show3_tenth = payoff[2][2]-show3*10;
     quiniela = payoff[4][0]/10L;
     quiniela_tenth = payoff[4][0]-quiniela*10;
     perfecta = payoff[3][0]/10L;
     perfecta_tenth = payoff[3][0]-perfecta*10;
     daily = payoff[3][2]/10L;
     daily_tenth = payoff[3][2]-daily*10;
     quin_double = payoff[4][2]/10L;
     quin_double_tenth = payoff[4][2]-quin_double*10;
     trifecta = payoff[3][1]/10L;
     trifecta_tenth = payoff[3][1]-trifecta*10;
     prfmsg(PAYOFF, race+1);
     prfmsg(PAYOF1, entries[race][0].first_odds, entries[race][0].name, win, win_tenth, place1, place1_tenth,
            show1, show1_tenth, entries[race][0].position);
     prfmsg(PAYOF2, entries[race][1].first_odds, entries[race][1].name, place2, place2_tenth, show2, show2_tenth,
            entries[race][1].position);
     prfmsg(PAYOF3, entries[race][2].first_odds, entries[race][2].name, show3, show3_tenth,
            entries[race][2].position);
     prfmsg(PAYOF4, entries[race][3].first_odds, entries[race][3].name);
     prfmsg(PAYOF5, perfecta, perfecta_tenth);
     prfmsg(PAYOF6, quiniela, quiniela_tenth);
     prfmsg(PAYOF7, trifecta, trifecta_tenth);
     switch (race+1) {
     case 2:
          prfmsg(PAYDBL, daily, daily_tenth);
          break;
     case 4:
     case 7:
     case 13:
          prfmsg(PAYQDL, quin_double, quin_double_tenth);
          break;
     case 5:
     case 10:
     case 14:
          prfmsg(PAYSUP, l2as(payoff[4][1]));
          break;
     case 9:
          prfmsg(PAYTRI, l2as(sys.jackpot));
          break;
     }
     prfmsg(PLSNOT, l2as(sys.tax_limit));
}

/* Settle one stored ticket, then schedule the next step of settlement. */
void pay_next_bet(void)
{
     int race;                      /* Race index associated with the tickets being settled. */
     long wager;                    /* Original stake retained before payout replaces the amount. */
     int delay;                     /* Seconds until the next track callback. */

     setmbk(messages);
     setbtv(bet_file);
     race = sys.race;
     if (qeqbtv(&race, 1)) {
          gabbtv(&bet, absbtv(), 1);
          wager = bet.amount;
          delbtv();
          figure_win();
          if (bet.amount != 0L) {
               if (bet.amount > sys.tax_limit) {
                    bet.amount -= bet.amount/5L;
               }
               if (sys.show_wins == 1 && sys.use_credits) {
                    usrnum = -1;
                    shocst("Horse Track II Payoff", "%s won %s credits.", bet.name, l2as(bet.amount));
               }
               if (log_wins) {
                    log_payoff(bet.name, bet.amount, bet.type, wager);
               }
          }
          if (onsys(bet.name)) {
               players[othusn].won += bet.amount;
               set_percent(&players[othusn]);
          }
          else {
               pay_absent_player();
          }
          if (onsys(bet.name)) {
               if (sys.use_credits) {
                    othuap->creds += bet.amount;
               }
               setbtv(bet_file);
               if (bet.amount != 0L) {
                    sys.wins++;
                    sys.paid += bet.amount;
                    setbtv(bet_file);
                    prfmsg(YOUWON, l2as(bet.amount));
                    name_bet();
                    if (othusp->state == module_number && othusp->substt == TELECO) {
                         prf(PURPLE);
                         outprf(othusn);
                         clrprf();
                    }
                    else {
                         injoth();
                         clrprf();
                    }
               }
               else {
                    prfmsg(YOULOS);
                    name_bet();
                    if (othusp->state == module_number && othusp->substt == TELECO) {
                         prf(PURPLE);
                         outprf(othusn);
                         clrprf();
                    }
                    else {
                         injoth();
                         clrprf();
                    }
               }
          }
          else {
               if (sys.use_credits) {
                    crdusr(bet.name, l2as(bet.amount), 0, 0);
               }
          }
          rtkick(1, pay_next_bet);
     }
     else {
          save_system();
          save_players();
          sys.race++;
          if (sys.race == RACES+1) {
               sys.race = 1;
               sys.day++;
               make_races();
               delay = sys.day_wait-180;
               sys.race_time = time(NULL)+(long)sys.day_wait;
               prfmlt(BETOPN);
               sys.betting_open = 1;
               prfmlt(NXTSET, sys.day_wait/60);
          }
          else {
               delay = sys.race_wait-180;
               sys.race_time = time(NULL)+(long)sys.race_wait;
               prfmlt(BETOPN);
               sys.betting_open = 1;
          }
          send_to(TO_TRACK);
          rtkick(delay, warn_bettors);
          rtkick(30, refresh_windows);
     }
}

/* Apply a payout to the account of a bettor who is offline. */
void pay_absent_player(void)
{
     setbtv(player_file);
     if (qeqbtv(bet.name, 0)) {
          gabbtv(&player, absbtv(), 0);
          player.won += bet.amount;
          set_percent(&player);
          updbtv(&player);
     }
}

/* Replace the stored wager amount with the ticket's computed payout. */
void figure_win(void)
{
     int race;                      /* Race index used to look up finishing positions and payoffs. */
     int tickets;                   /* Number of qualifying combinations for the wager. */

     race = sys.race-1;
     first_lane = entries[race][0].first_odds;
     second_lane = entries[race][1].first_odds;
     third_lane = entries[race][2].first_odds;
     fourth_lane = entries[race][3].first_odds;
     switch (bet.type) {
     case WIN_BET:
          if (bet.horse[0] == first_lane) {
               bet.amount = bet.amount*payoff[0][0];
               bet.amount = bet.amount/10L;
               return;
          }
          bet.amount = 0L;
          break;
     case PLACE_BET:
          if (bet.horse[0] == first_lane) {
               bet.amount = bet.amount*payoff[0][1];
               bet.amount = bet.amount/10L;
               return;
          }
          if (bet.horse[0] == second_lane) {
               bet.amount = bet.amount*payoff[1][1];
               bet.amount = bet.amount/10L;
               return;
          }
          bet.amount = 0L;
          break;
     case SHOW_BET:
          if (bet.horse[0] == first_lane) {
               bet.amount = bet.amount*payoff[0][2];
               bet.amount = bet.amount/10L;
               return;
          }
          if (bet.horse[0] == second_lane) {
               bet.amount = bet.amount*payoff[1][2];
               bet.amount = bet.amount/10L;
               return;
          }
          if (bet.horse[0] == third_lane) {
               bet.amount = bet.amount*payoff[2][2];
               bet.amount = bet.amount/10L;
               return;
          }
          bet.amount = 0L;
          break;
     case PERFECTA:
          if (bet.horse[0] == first_lane && bet.horse[1] == second_lane) {
               bet.amount = bet.amount*payoff[3][0];
               bet.amount = bet.amount/10L;
               return;
          }
          bet.amount = 0L;
          break;
     case TRIFECTA_KEY:
          tickets = trifecta_key_tickets();
          if (tickets > 0) {
               bet.amount = bet.amount*payoff[3][1]/tickets;
               bet.amount = bet.amount/10L;
               return;
          }
          bet.amount = 0L;
          break;
     case QUINIELA:
          if ((bet.horse[0] == first_lane && bet.horse[1] == second_lane)
              || (bet.horse[0] == second_lane && bet.horse[1] == first_lane)) {
               bet.amount = bet.amount*payoff[4][0];
               bet.amount = bet.amount/10L;
               return;
          }
          bet.amount = 0L;
          break;
     case QUINIELA_BOX:
          tickets = quiniela_box_tickets();
          if (tickets > 0) {
               bet.amount = bet.amount*payoff[4][0]/tickets;
               bet.amount = bet.amount/10L;
               return;
          }
          bet.amount = 0L;
          break;
     case TRIFECTA:
          if (is_trifecta()) {
               bet.amount = bet.amount*payoff[3][1];
               bet.amount = bet.amount/10L;
               return;
          }
          bet.amount = 0L;
          break;
     case TRIFECTA_BOX:
          tickets = trifecta_box_tickets();
          if (tickets > 0) {
               bet.amount = bet.amount*payoff[3][1]/tickets;
               bet.amount = bet.amount/10L;
               return;
          }
          bet.amount = 0L;
          break;
     case SUPERFECTA:
          if (bet.horse[0] == first_lane && bet.horse[1] == second_lane && bet.horse[2] == third_lane
              && bet.horse[3] == fourth_lane) {
               bet.amount = payoff[4][1];
               return;
          }
          bet.amount = 0L;
          break;
     case DAILY_DOUBLE:
          if (entries[race-1][0].first_odds == bet.horse[0] && bet.horse[1] == first_lane) {
               bet.amount = bet.amount*payoff[3][2];
               bet.amount = bet.amount/10L;
               return;
          }
          bet.amount = 0L;
          break;
     case QUINIELA_DOUBLE:
          if (is_quiniela_double()) {
               bet.amount = bet.amount*payoff[4][2];
               bet.amount = bet.amount/10L;
               return;
          }
          bet.amount = 0L;
          break;
     case TRI_SUPER:
          if (is_tri_super()) {
               bet.amount = sys.jackpot;
               sys.jackpot = NEW_JACKPOT;
               sys.jackpot_bets = 0L;
               return;
          }
          sys.jackpot_bets += bet.amount;
          sys.jackpot += bet.amount/4L;
          if (sys.jackpot > sys.jackpot_limit) {
               sys.jackpot = sys.jackpot_limit;
          }
          bet.amount = 0L;
          break;
     }
}

/* Check the first three finishers in each of the two tri-super races. */
int is_tri_super(void)
{
     if (entries[sys.race-2][0].first_odds != bet.horse[0]) {
          return 0;
     }
     if (entries[sys.race-2][1].first_odds != bet.horse[1]) {
          return 0;
     }
     if (entries[sys.race-2][2].first_odds != bet.horse[2]) {
          return 0;
     }
     if (bet.horse[3] != first_lane) {
          return 0;
     }
     if (bet.horse[4] != second_lane) {
          return 0;
     }
     if (bet.horse[5] != third_lane) {
          return 0;
     }
     return 1;
}

/* Check the first two finishers in each leg without requiring their order. */
int is_quiniela_double(void)
{
     int race;                      /* Race index used to find the related finishing order. */

     race = sys.race-1;
     if (entries[race-1][0].first_odds != bet.horse[0] && entries[race-1][1].first_odds != bet.horse[0]) {
          return 0;
     }
     if (entries[race-1][0].first_odds != bet.horse[1] && entries[race-1][1].first_odds != bet.horse[1]) {
          return 0;
     }
     if (bet.horse[2] != first_lane && bet.horse[2] != second_lane) {
          return 0;
     }
     if (bet.horse[3] != first_lane && bet.horse[3] != second_lane) {
          return 0;
     }
     return 1;
}

/* Count the winning combinations covered by a trifecta key. */
int trifecta_key_tickets(void)
{
     int picks[PICKS];              /* Selections used to test the keyed combinations. */
     int i;
     int found;                     /* Count of eligible selections in the ticket. */

     picks[0] = bet.horse[0];
     picks[1] = bet.horse[1];
     picks[2] = bet.horse[2];
     picks[3] = bet.horse[3];
     picks[4] = bet.horse[4];
     picks[5] = bet.horse[5];
     if (bet.horse[0] != first_lane) {
          return 0;
     }
     found = 0;
     for (i = 0 ; i < PICKS ; i++) {
          if (picks[i] == first_lane) {
               found = 1;
          }
     }
     if (!found) {
          return 0;
     }
     found = 0;
     for (i = 0 ; i < PICKS ; i++) {
          if (picks[i] == second_lane) {
               found = 1;
          }
     }
     if (!found) {
          return 0;
     }
     found = 0;
     for (i = 0 ; i < PICKS ; i++) {
          if (picks[i] == third_lane) {
               found = 1;
          }
     }
     if (!found) {
          return 0;
     }
     found = 0;
     for (i = 0 ; i < PICKS ; i++) {
          if (picks[i] != NO_PICK) {
               found++;
          }
     }
     sys.picks_bet = found;
     found--;
     switch (found) {
     case 2:
          return 2;
     case 3:
          return 6;
     case 4:
          return 24;
     case 5:
          return 120;
     }
     return 0;
}

/* Check the three selections against the exact finishing order. */
int is_trifecta(void)
{
     if (bet.horse[0] == first_lane && bet.horse[1] == second_lane && bet.horse[2] == third_lane) {
          return 1;
     }
     return 0;
}

/* Count the payable combinations covered by a quiniela box. */
int quiniela_box_tickets(void)
{
     int picks[PICKS];              /* Selections copied for the combination check. */
     int i;
     int found;                     /* Count of eligible selections in the ticket. */

     picks[0] = bet.horse[0];
     picks[1] = bet.horse[1];
     picks[2] = bet.horse[2];
     picks[3] = bet.horse[3];
     picks[4] = bet.horse[4];
     picks[5] = bet.horse[5];
     found = 0;
     for (i = 0 ; i < PICKS ; i++) {
          if (picks[i] == first_lane) {
               found = 1;
          }
     }
     if (!found) {
          return 0;
     }
     found = 0;
     for (i = 0 ; i < PICKS ; i++) {
          if (picks[i] == second_lane) {
               found = 1;
          }
     }
     if (!found) {
          return 0;
     }
     found = 0;
     for (i = 0 ; i < PICKS ; i++) {
          if (picks[i] != NO_PICK) {
               found++;
          }
     }
     sys.picks_bet = found;
     found--;
     switch (found) {
     case 2:
          return 6;
     case 3:
          return 12;
     case 4:
          return 60;
     case 5:
          return 360;
     }
     return 0;
}

/* Count the payable combinations covered by a trifecta box. */
int trifecta_box_tickets(void)
{
     int picks[PICKS];              /* Selections copied for the combination check. */
     int i;
     int found;                     /* Count of eligible selections in the ticket. */

     picks[0] = bet.horse[0];
     picks[1] = bet.horse[1];
     picks[2] = bet.horse[2];
     picks[3] = bet.horse[3];
     picks[4] = bet.horse[4];
     picks[5] = bet.horse[5];
     found = 0;
     for (i = 0 ; i < PICKS ; i++) {
          if (picks[i] == first_lane) {
               found = 1;
          }
     }
     if (!found) {
          return 0;
     }
     found = 0;
     for (i = 0 ; i < PICKS ; i++) {
          if (picks[i] == second_lane) {
               found = 1;
          }
     }
     if (!found) {
          return 0;
     }
     found = 0;
     for (i = 0 ; i < PICKS ; i++) {
          if (picks[i] == third_lane) {
               found = 1;
          }
     }
     if (!found) {
          return 0;
     }
     found = 0;
     for (i = 0 ; i < PICKS ; i++) {
          if (picks[i] != NO_PICK) {
               found++;
          }
     }
     sys.picks_bet = found;
     found--;
     switch (found) {
     case 2:
          return 6;
     case 3:
          return 24;
     case 4:
          return 120;
     case 5:
          return 720;
     }
     return 0;
}

/* List the caller's stored tickets for the selected race. */
void list_bets(int race)
{
     int found;                     /* Whether at least one ticket was listed. */

     found = 0;
     setbtv(bet_file);
     prfmsg(YORBET, race);
     if (qeqbtv(usaptr->userid, 0)) {
          gabbtv(&bet, absbtv(), 0);
          if (bet.race == race) {
               found = 1;
               show_bet(bet.type);
               outprf(usrnum);
          }
          while (qnxbtv()) {
               gabbtv(&bet, absbtv(), 0);
               if (!sameas(bet.name, usaptr->userid)) {
                    break;
               }
               if (bet.race == race) {
                    found = 1;
                    show_bet(bet.type);
                    outprf(usrnum);
               }
          }
     }
     if (!found) {
          prfmsg(NOBETS);
     }
     else {
          prfmsg(BETDON);
     }
}

/* Print the ticket description, selections, and amount for its wager type. */
void show_bet(int type)
{
     prfmsg(YOUBET, l2as(bet.amount));
     switch (type) {
     case WIN_BET:
          prf("WIN on horse %d", bet.horse[0]);
          break;
     case PLACE_BET:
          prf("PLACE on horse %d", bet.horse[0]);
          break;
     case SHOW_BET:
          prf("SHOW on horse %d", bet.horse[0]);
          break;
     case PERFECTA:
          prf("PERFECTA on horses %d-%d", bet.horse[0], bet.horse[1]);
          break;
     case TRIFECTA_KEY:
          prf("TRIFECTA KEY on horses %d %d-%d", bet.horse[0], bet.horse[1], bet.horse[2]);
          if (bet.horse[3] != NO_PICK) {
               prf("-%d", bet.horse[3]);
          }
          if (bet.horse[4] != NO_PICK) {
               prf("-%d", bet.horse[4]);
          }
          if (bet.horse[5] != NO_PICK) {
               prf("-%d", bet.horse[5]);
          }
          break;
     case QUINIELA:
          prf("QUINIELLA on horses %d-%d", bet.horse[0], bet.horse[1]);
          break;
     case QUINIELA_BOX:
          prf("QUINIELA BOX on horses %d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2]);
          if (bet.horse[3] != NO_PICK) {
               prf("-%d", bet.horse[3]);
          }
          if (bet.horse[4] != NO_PICK) {
               prf("-%d", bet.horse[4]);
          }
          if (bet.horse[5] != NO_PICK) {
               prf("-%d", bet.horse[5]);
          }
          break;
     case TRIFECTA:
          prf("TRIFECTA on horses %d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2]);
          break;
     case TRIFECTA_BOX:
          prf("TRIFECTA BOX on horses %d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2]);
          if (bet.horse[3] != NO_PICK) {
               prf("-%d", bet.horse[3]);
          }
          if (bet.horse[4] != NO_PICK) {
               prf("-%d", bet.horse[4]);
          }
          if (bet.horse[5] != NO_PICK) {
               prf("-%d", bet.horse[5]);
          }
          break;
     case SUPERFECTA:
          prf("SUPERFECTA on horses %d-%d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2], bet.horse[3]);
          break;
     case DAILY_DOUBLE:
          prf("DAILY DOUBLE on horses %d-%d", bet.horse[0], bet.horse[1]);
          break;
     case QUINIELA_DOUBLE:
          prf("QUINIELA DOUBLE on horses %d-%d %d-%d", bet.horse[0], bet.horse[1], bet.horse[2], bet.horse[3]);
          break;
     case TRI_SUPER:
          prf("TRI-SUPER horses %d-%d-%d %d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2], bet.horse[3],
              bet.horse[4], bet.horse[5]);
          break;
     }
     prf("\n");
}

/* Refresh each race watcher's private list of tickets over the race display. */
void show_watchers_bets(void)
{
#ifdef GCWINNT
     for (othusn = 0 ; othusn < nterms ; othusn++) {
          othusp = usroff(othusn);
#else
     for (othusn = 0, othusp = user ; othusn < nterms ; othusn++, othusp++, othuap++) {
#endif
          othuap = uacoff(othusn);
          if (othusp->state == module_number && othusp->substt == WATCHING) {
               show_race_bets();
               outmlt(othusn);
               clrmlt();
          }
     }
}

/* Draw up to seven tickets for the selected race on the watcher's screen. */
void show_race_bets(void)
{
     int race;                      /* Race index for this ticket list. */
     int row;                       /* Screen row used for the next ticket. */

     setbtv(bet_file);
     race = sys.race;
     row = 0;
     if (!qeqbtv(othuap->userid, 0)) {
          return;
     }
     gabbtv(&bet, absbtv(), 0);
     if (bet.race == race) {
          draw_bet(row, bet.type);
          row++;
     }
     while (qnxbtv()) {
          gabbtv(&bet, absbtv(), 0);
          if (!sameas(othuap->userid, bet.name)) {
               return;
          }
          if (bet.race == race) {
               draw_bet(row, bet.type);
               row++;
          }
          if (row == 7) {
               return;
          }
     }
}

/* Format a ticket for a specific row of the race display. */
void draw_bet(int row, int type)
{
     char text[50];                 /* Ticket label formatted for the race overlay. */

     setmem(text, sizeof(text), 0);
     switch (type) {
     case WIN_BET:
          sprintf(text, "WIN on horse %d", bet.horse[0]);
          break;
     case PLACE_BET:
          sprintf(text, "PLACE on horse %d", bet.horse[0]);
          break;
     case SHOW_BET:
          sprintf(text, "SHOW on horse %d", bet.horse[0]);
          break;
     case PERFECTA:
          sprintf(text, "PERFECTA on horses %d-%d", bet.horse[0], bet.horse[1]);
          break;
     case TRIFECTA_KEY:
          sprintf(text, "TRIFECTA KEY on horses %d %d-%d", bet.horse[0], bet.horse[1], bet.horse[2]);
          if (bet.horse[3] != NO_PICK) {
               strcat(text, spr("-%d", bet.horse[3]));
          }
          if (bet.horse[4] != NO_PICK) {
               strcat(text, spr("-%d", bet.horse[4]));
          }
          if (bet.horse[5] != NO_PICK) {
               strcat(text, spr("-%d", bet.horse[5]));
          }
          break;
     case QUINIELA:
          sprintf(text, "QUINIELA on horses %d-%d", bet.horse[0], bet.horse[1]);
          break;
     case QUINIELA_BOX:
          sprintf(text, "QUINIELA BOX on horses %d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2]);
          if (bet.horse[3] != NO_PICK) {
               strcat(text, spr("-%d", bet.horse[3]));
          }
          if (bet.horse[4] != NO_PICK) {
               strcat(text, spr("-%d", bet.horse[4]));
          }
          if (bet.horse[5] != NO_PICK) {
               strcat(text, spr("-%d", bet.horse[5]));
          }
          break;
     case TRIFECTA:
          sprintf(text, "TRIFECTA on horses %d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2]);
          break;
     case TRIFECTA_BOX:
          sprintf(text, "TRIFECTA BOX on horses %d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2]);
          if (bet.horse[3] != NO_PICK) {
               strcat(text, spr("-%d", bet.horse[3]));
          }
          if (bet.horse[4] != NO_PICK) {
               strcat(text, spr("-%d", bet.horse[4]));
          }
          if (bet.horse[5] != NO_PICK) {
               strcat(text, spr("-%d", bet.horse[5]));
          }
          break;
     case SUPERFECTA:
          sprintf(text, "SUPERFECTA on horses %d-%d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2],
                  bet.horse[3]);
          break;
     case DAILY_DOUBLE:
          sprintf(text, "DAILY DOUBLE on horses %d-%d", bet.horse[0], bet.horse[1]);
          break;
     case QUINIELA_DOUBLE:
          sprintf(text, "QUINIELA DOUBLE on horses %d-%d %d-%d", bet.horse[0], bet.horse[1], bet.horse[2],
                  bet.horse[3]);
          break;
     case TRI_SUPER:
          sprintf(text, "TRI-SUPER horses %d-%d-%d %d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2],
                  bet.horse[3], bet.horse[4], bet.horse[5]);
          break;
     }
     prfmlt(PRNBETS, row+16, text);
     prfmlt(PRNBETSR, rip_number(row*10+256), text);
     prfmlt(ESCB3740);
}

/* Convert fractional odds to an implied probability in ten-thousandths. */
int chance_of(int odds, int odds_to)
{
     int chance;                    /* Implied probability in ten-thousandths. */
     long part;                     /* Intermediate odds conversion kept at long precision. */

     part = 10000L*(long)odds_to;
     chance = part/(odds+odds_to);
     return chance;
}

/* Adjust the race odds to account for a registered wager. */
void move_odds(void)
{
     long weight;                   /* Adjustment scaled from the wager. */
     int i;

     weight = 100L*bet.amount/sys.max_bet;
     for (i = 0 ; i < FIELD ; i++) {
          if (i == bet.horse[0] || i == bet.horse[1] || i == bet.horse[2] || i == bet.horse[3]
              || i == bet.horse[4] || i == bet.horse[5]) {
               entries[bet.race-1][i].chance += (int)(100L*weight/100L);
               entries[bet.race-1][i].bets++;
          }
          else {
               entries[bet.race-1][i].chance -= (int)(40L*weight/100L);
          }
          if (entries[bet.race-1][i].chance < 0) {
               entries[bet.race-1][i].chance = 0;
          }
          if (entries[bet.race-1][i].chance > 5000) {
               entries[bet.race-1][i].chance = 5000;
          }
     }
     for (i = 0 ; i < FIELD ; i++) {
          entries[bet.race-1][i].odds = odds_of(entries[bet.race-1][i].chance);
          entries[bet.race-1][i].odds_to = odds_to_of(entries[bet.race-1][i].chance);
     }
}

/* Convert an implied probability to the numerator of the displayed odds. */
int odds_of(int chance)
{
     if (chance < 322) {
          return 30;
     }
     if (chance < 476) {
          return 20;
     }
     if (chance < 625) {
          return 15;
     }
     if (chance < 769) {
          return 12;
     }
     if (chance < 909) {
          return 10;
     }
     if (chance < 1000) {
          return 9;
     }
     if (chance < 1111) {
          return 8;
     }
     if (chance < 1250) {
          return 7;
     }
     if (chance < 1428) {
          return 6;
     }
     if (chance < 1666) {
          return 5;
     }
     if (chance < 1818) {
          return 9;
     }
     if (chance < 2000) {
          return 4;
     }
     if (chance < 2222) {
          return 7;
     }
     if (chance < 2500) {
          return 3;
     }
     if (chance < 2857) {
          return 5;
     }
     if (chance < 3333) {
          return 2;
     }
     if (chance < 4000) {
          return 3;
     }
     return 6;
}

/* Convert an implied probability to the denominator of the displayed odds. */
int odds_to_of(int chance)
{
     if (chance < 322) {
          return 1;
     }
     if (chance < 476) {
          return 1;
     }
     if (chance < 625) {
          return 1;
     }
     if (chance < 769) {
          return 1;
     }
     if (chance < 909) {
          return 1;
     }
     if (chance < 1000) {
          return 1;
     }
     if (chance < 1111) {
          return 1;
     }
     if (chance < 1250) {
          return 1;
     }
     if (chance < 1428) {
          return 1;
     }
     if (chance < 1666) {
          return 1;
     }
     if (chance < 1818) {
          return 2;
     }
     if (chance < 2000) {
          return 1;
     }
     if (chance < 2222) {
          return 2;
     }
     if (chance < 2500) {
          return 1;
     }
     if (chance < 2857) {
          return 2;
     }
     if (chance < 3333) {
          return 1;
     }
     if (chance < 4000) {
          return 2;
     }
     return 5;
}

/* Update changed betting windows and their post times on the refresh timer. */
void refresh_windows(void)
{
     int i;

     setmbk(messages);
     for (i = 0 ; i < RACES ; i++) {
          if (races[i].is_changed == 1) {
               races[i].is_changed = 0;
               pmlt("\x1B[s\n");
               draw_odds(i);
               send_to_bettors(i);
               show_quinielas(i);
               pmlt("\n\x1B[u");
               send_to_bettors(i);
               clrprf();
               echo_on(i);
          }
     }
     for (i = 0 ; i < nterms ; i++) {
          if (USRCLS(USR(i)) == ACTUSR && USR(i)->state == module_number && players[i].rip == 0
              && (USR(i)->substt == BETWIN || USR(i)->substt == ENTHOR || USR(i)->substt == ENTBET
                  || USR(i)->substt == PROPOS || USR(i)->substt == PRORAC)) {
               show_post_time();
               if (USR(i)->substt == PRORAC) {
                    prfmsg(PRORACU);
               }
               else {
                    prfmsg(USR(i)->substt);
               }
               outprf(i);
          }
     }
     clrprf();
     if (sys.betting_open == 1) {
          rtkick(30, refresh_windows);
     }
}

/* Redraw the displayed odds for the selected race. */
void draw_odds(int race)
{
     int i;

     for (i = 0 ; i < FIELD ; i++) {
          prfmlt(UPDBET, i+8, entries[race][i].odds, entries[race][i].odds_to);
     }
     prfmlt(BETDISO, entries[race][0].odds, entries[race][0].odds_to,
            entries[race][1].odds, entries[race][1].odds_to, entries[race][2].odds, entries[race][2].odds_to,
            entries[race][3].odds, entries[race][3].odds_to, entries[race][4].odds, entries[race][4].odds_to,
            entries[race][5].odds, entries[race][5].odds_to, entries[race][6].odds, entries[race][6].odds_to,
            entries[race][7].odds, entries[race][7].odds_to, entries[race][8].odds, entries[race][8].odds_to,
            entries[race][9].odds, entries[race][9].odds_to);
}

/* Flush the buffered update to callers viewing the given betting window. */
void send_to_bettors(int race)
{
     int i;

     for (i = 0 ; i < nterms ; i++) {
          if (USR(i)->state == module_number
              && (USR(i)->substt == BETWIN || USR(i)->substt == ENTHOR || USR(i)->substt == ENTBET)
              && players[i].race == race+1) {
               btuech(i, 0);
               outmlt(i);
          }
     }
     clrprf();
}

/* Restore input echo for the bettors viewing the given race. */
void echo_on(int race)
{
     int i;

     for (i = 0 ; i < nterms ; i++) {
          if (USR(i)->state == module_number
              && (USR(i)->substt == BETWIN || USR(i)->substt == ENTHOR || USR(i)->substt == ENTBET)
              && players[i].race == race+1) {
               btuech(i, 1);
          }
     }
}

/* Print the horses currently leading the running race. */
void show_leaders(void)
{
     int i;

     for (i = 0 ; i < FIELD ; i++) {
          if (races[sys.race-1].place[i] == 1) {
               prfmlt(INFRST, i, entries[sys.race-1][i].name, races[sys.race-1].behind[i]);
          }
     }
     for (i = 0 ; i < FIELD ; i++) {
          if (races[sys.race-1].place[i] == 2) {
               prfmlt(INSEND, i, entries[sys.race-1][i].name, races[sys.race-1].behind[i]);
          }
     }
     for (i = 0 ; i < FIELD ; i++) {
          if (races[sys.race-1].place[i] == 3) {
               prfmlt(INTHRD, i, entries[sys.race-1][i].name, races[sys.race-1].behind[i]);
          }
     }
}

/* Build and display rankings by credits won and payout percentage. */
void show_high_scores(void)
{
     int i;
     struct score score[2][TOP_ROWS]; /* Separate rankings for credits won and payout percentage. */

     setmem(score, sizeof(score), 0);
     setbtv(player_file);
     i = 0;
     if (qhibtv(1)) {
          gabbtv(&player, absbtv(), 1);
          strcpy(score[0][i].name, player.name);
          score[0][i].value = player.won;
          i = 1;
          while (qprbtv()) {
               gabbtv(&player, absbtv(), 1);
               strcpy(score[0][i].name, player.name);
               score[0][i].value = player.won;
               i++;
               if (i == TOP_ROWS) {
                    break;
               }
          }
     }
     i = 0;
     if (qhibtv(2)) {
          gabbtv(&player, absbtv(), 2);
          strcpy(score[1][i].name, player.name);
          score[1][i].value = player.percent;
          i = 1;
          while (qprbtv()) {
               gabbtv(&player, absbtv(), 2);
               strcpy(score[1][i].name, player.name);
               score[1][i].value = player.percent;
               i++;
               if (i == TOP_ROWS) {
                    break;
               }
          }
     }
     prfmsg(TOPTEN);
     for (i = 0 ; i < TOP_ROWS ; i++) {
          if (strlen(score[0][i].name) == 0 && strlen(score[1][i].name) == 0) {
               break;
          }
          prfmsg(TOPTN1, score[0][i].name, l2as(score[0][i].value), score[1][i].name, l2as(score[1][i].value));
     }
}

/* Save the records of currently logged-on track players. */
void save_players(void)
{
     setmbk(messages);
     setbtv(player_file);
     for (othusn = 0 ; othusn < nterms ; othusn++) {
          if (qeqbtv(players[othusn].name, 0)) {
               gabbtv(NULL, absbtv(), 0);
               updbtv(&players[othusn]);
          }
     }
}

/* Describe the selected wager type and horses without the wager amount. */
void name_bet(void)
{
     switch (bet.type) {
     case WIN_BET:
          prf("WIN on horse %d", bet.horse[0]);
          break;
     case PLACE_BET:
          prf("PLACE on horse %d", bet.horse[0]);
          break;
     case SHOW_BET:
          prf("SHOW on horse %d", bet.horse[0]);
          break;
     case PERFECTA:
          prf("PERFECTA on horses %d-%d", bet.horse[0], bet.horse[1]);
          break;
     case TRIFECTA_KEY:
          prf("TRIFECTA KEY on horses %d %d-%d", bet.horse[0], bet.horse[1], bet.horse[2]);
          if (bet.horse[3] != NO_PICK) {
               prf("-%d", bet.horse[3]);
          }
          if (bet.horse[4] != NO_PICK) {
               prf("-%d", bet.horse[4]);
          }
          if (bet.horse[5] != NO_PICK) {
               prf("-%d", bet.horse[5]);
          }
          break;
     case QUINIELA:
          prf("QUINIELA on horses %d-%d", bet.horse[0], bet.horse[1]);
          break;
     case QUINIELA_BOX:
          prf("QUINIELA BOX on horses %d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2]);
          if (bet.horse[3] != NO_PICK) {
               prf("-%d", bet.horse[3]);
          }
          if (bet.horse[4] != NO_PICK) {
               prf("-%d", bet.horse[4]);
          }
          if (bet.horse[5] != NO_PICK) {
               prf("-%d", bet.horse[5]);
          }
          break;
     case TRIFECTA:
          prf("TRIFECTA on horses %d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2]);
          break;
     case TRIFECTA_BOX:
          prf("TRIFECTA BOX on horses %d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2]);
          if (bet.horse[3] != NO_PICK) {
               prf("-%d", bet.horse[3]);
          }
          if (bet.horse[4] != NO_PICK) {
               prf("-%d", bet.horse[4]);
          }
          if (bet.horse[5] != NO_PICK) {
               prf("-%d", bet.horse[5]);
          }
          break;
     case SUPERFECTA:
          prf("SUPERFECTA on horses %d-%d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2], bet.horse[3]);
          break;
     case DAILY_DOUBLE:
          prf("DAILY DOUBLE on horses %d-%d", bet.horse[0], bet.horse[1]);
          break;
     case QUINIELA_DOUBLE:
          prf("QUINIELA DOUBLE on horses %d-%d %d-%d", bet.horse[0], bet.horse[1], bet.horse[2], bet.horse[3]);
          break;
     case TRI_SUPER:
          prf("TRI-SUPER horses %d-%d-%d %d-%d-%d", bet.horse[0], bet.horse[1], bet.horse[2], bet.horse[3],
              bet.horse[4], bet.horse[5]);
          break;
     }
     prf("\n");
}

/* List BBS callers and identify their activity at the track. */
void scan_users(void)
{
     int i;

     prfmsg(SCANTO);
     for (i = 0 ; i < nterms ; i++) {
          if (USR(i)->state == module_number) {
               othuap = uacoff(i);
               prfmsg(SCANME, othuap->userid);
               if (USR(i)->substt == WATCHING) {
                    prf("Watching Race\n");
               }
               else if (USR(i)->substt == TELECO) {
                    prf("Teleconference\n");
               }
               else if (USR(i)->substt == BETWIN || USR(i)->substt == ENTBET || USR(i)->substt == ENTHOR) {
                    prf("Betting Window\n");
               }
               else if (USR(i)->substt == PRORAC || USR(i)->substt == PROPOS) {
                    prf("Reading Program\n");
               }
               else {
                    prf("Unknown");
               }
          }
     }
}

/* Reset track accounting and player score totals. */
void reset_scores(void)
{
     int number;                    /* Key used to locate the track's totals record. */

     setbtv(player_file);
     if (qhibtv(1)) {
          gabbtv(&player, absbtv(), 1);
          if (player.won != 0L) {
               player.won = 0L;
               updbtv(&player);
               qhibtv(1);
               gabbtv(&player, absbtv(), 1);
               while (player.won != 0L) {
                    player.won = 0L;
                    updbtv(&player);
                    ghibtv(&player, 1);
               }
          }
     }
     for (number = 0 ; number < nterms ; number++) {
          players[number].wagered = 0L;
          players[number].won = 0L;
          players[number].percent = 0;
     }
     save_system();
     setbtv(system_file);
     number = 1;
     geqbtv(&sys, &number, 0);
     sys.wagered = 0L;
     sys.paid = 0L;
     sys.wins = 0;
     sys.bets = 0;
     sys.record = 0;
     setmem(sys.champion, HORSE_NAME, 0);
     strcpy(sys.champion, "-------------------");
     sys.record = 999;
     updbtv(&sys);
}

#include "license.h"

/* Calculate the movement allowance for a horse from its lane's opening odds. */
int speed_of(int lane)
{
     int odds;                      /* Opening odds scaled by ten. */

     odds = entries[sys.race-1][lane].first_odds*10/entries[sys.race-1][lane].first_odds_to;
     if (odds <= 20) {
          return 10;
     }
     if (odds <= 30) {
          return 9;
     }
     if (odds <= 40) {
          return 8;
     }
     if (odds <= 50) {
          return 7;
     }
     if (odds <= 80) {
          return 6;
     }
     if (odds < 120) {
          return 5;
     }
     if (odds <= 200) {
          return 4;
     }
     return 3;
}

/* Find a horse by name and print its lifetime record and recent form. */
void look_up_horse(void)
{
     int i, j;
     int place;                     /* Recorded finishing place shown in the form. */
     char starts[10], wins[10], places[10], shows[10], fourths[10]; /* Formatted career totals for the report. */
     char quarter[10], three_quarters[10], finish[10]; /* Formatted checkpoint and finish figures. */
     char name[HORSE_NAME];         /* Horse name copied from the query. */

     rstrin();
     if (strlen(margv[1]) >= HORSE_NAME) {
          return;
     }
     setmem(name, HORSE_NAME, 0);
     strcpy(name, margv[1]);
     setbtv(horse_file);
     if (qeqbtv(name, 0)) {
          gabbtv(&horse, absbtv(), 0);
          if (usaptr->ansifl&ANSON) {
               prfmsg(TOPSCR);
               sprintf(starts, "%ld", horse.starts);
               sprintf(wins, "%ld", horse.wins);
               sprintf(places, "%ld", horse.places);
               sprintf(shows, "%ld", horse.shows);
               sprintf(fourths, "%ld", horse.fourths);
               prfmsg(HORINF, horse.name, horse.grade, starts, wins, places, shows, fourths);
               for (i = 0 ; i < FORMS ; i++) {
                    place = horse.quarter[i];
                    if (place > 99) {
                         place /= 100;
                         sprintf(quarter, "%d-%d", place, horse.quarter[i]-place*100);
                    }
                    else {
                         sprintf(quarter, "%d", place);
                    }
                    place = horse.three_quarters[i];
                    if (place > 99) {
                         place /= 100;
                         sprintf(three_quarters, "%d-%d", place, horse.three_quarters[i]-place*100);
                    }
                    else {
                         sprintf(three_quarters, "%d", place);
                    }
                    place = horse.finish[i];
                    if (place > 99) {
                         place /= 100;
                         sprintf(finish, "%d-%d", place, horse.finish[i]-place*100);
                    }
                    else {
                         sprintf(finish, "%d", place);
                    }
                    prfmsg(HORINF2, horse.date[i], horse.day[i], horse.race[i], horse.best_time[i], horse.post[i],
                           quarter, three_quarters, finish, horse.seconds[i], horse.run_grade[i],
                           horse.leader[i][0], horse.leader[i][1], horse.leader[i][2]);
               }
               prfmsg(HORINF3);
          }
          else {
               prfmsg(HOINF, horse.name, horse.odds, horse.odds_to, (int)horse.starts, (int)horse.wins,
                      (int)horse.places, (int)horse.shows, horse.percent);
          }
          i = race_of(horse.name);
          if (i == -1) {
               prfmsg(NOTFET);
               prfmsg(TOPRES);
          }
          else {
               j = post_of(horse.name, i);
               if (i < sys.race-1) {
                    prfmsg(WASFEAT, i+1, entries[i][j].post, j+1);
                    prfmsg(TOPRES);
               }
               else {
                    prfmsg(ISFEAT, i+1, j);
                    prfmsg(TOPRES);
               }
          }
     }
     else {
          prfmsg(NOTHER, margv[1]);
     }
}

/* Show the day's favorite in each race and its projected chance. */
void show_preview(void)
{
     int post;                      /* Post of the favorite being tracked. */
     int best;                      /* Best current betting probability seen so far. */
     int hidden;                    /* Post with the best chance weighted by prior performance. */
     long chance;                   /* Calculated chance for the current horse. */
     long most;                     /* Highest chance seen for the current race. */
     int race;                      /* Race card being examined. */
     int i;

     prfmsg(TOPSCR);
     if (sys.race != 1) {
          prfmsg(PREWIN);
          for (race = 0 ; race < sys.race-1 ; race++) {
               post = -1;
               best = 0;
               for (i = 0 ; i < FIELD ; i++) {
                    if (chance_of(entries[race][i].odds, entries[race][i].odds_to) > best) {
                         best = chance_of(entries[race][i].odds, entries[race][i].odds_to);
                         post = i;
                    }
               }
               prfmsg(PREWIN1, race+1, races[race].grade, entries[race][0].post, entries[race][0].name,
                      entries[race][0].position, entries[race][0].odds, entries[race][0].odds_to,
                      entries[race][post].name, post+1, entries[race][post].position, entries[race][post].odds,
                      entries[race][post].odds_to);
          }
     }
     prfmsg(PREVIEW);
     race = sys.race;
     race--;
     for ( ; race < RACES ; race++) {
          post = -1;
          best = 0;
          chance = 0L;
          most = 0L;
          for (i = 0 ; i < FIELD ; i++) {
               if (best < (chance = chance_of(entries[race][i].odds, entries[race][i].odds_to))) {
                    best = chance;
                    post = i;
               }
               chance = chance_of(entries[race][i].first_odds, entries[race][i].first_odds_to);
               chance = chance*(entries[race][i].percent+1)/100L;
               if (chance > most) {
                    hidden = i;
                    most = chance;
               }
          }
          if (sys.race-1 == race) {
               prfmsg(BLUEBAK);
          }
          else {
               prfmsg(BLAKBAK);
          }
          prfmsg(PREVIEW1, race+1, races[race].grade, entries[race][post].post, entries[race][post].name,
                 entries[race][post].odds, entries[race][post].odds_to, entries[race][hidden].post,
                 entries[race][hidden].name, entries[race][hidden].odds, entries[race][hidden].odds_to);
     }
     prfmsg(BLAKBAK);
     prfmsg(TOPRES);
}

/* Display the minutes until the next race. */
void show_post_time(void)
{
     long minutes;                  /* Time until the next post. */

     minutes = (sys.race_time-time(NULL))/60L+1L;
     prfmsg(POSTT, minutes);
}

/* Parse a quick-bet command into a wager and send it through ticket validation. */
void quick_bet(void)
{
     long amount;                   /* Stake parsed from the command. */
     int word;                      /* Position of the next command argument. */
     int picks[PICKS];              /* Post selections parsed from the command. */
     int type;                      /* Wager type decoded from the command. */
     int count;                     /* Number of picks needed for the wager. */

     if (!sys.betting_open) {
          prfmsg(BETCLS);
          return;
     }
     if (cur->bets[sys.race-1] >= sys.max_bets) {
          prfmsg(ONLYL, sys.max_bets);
          return;
     }
     type = -1;
     if (sameas(margv[1], "W")) {
          type = WIN_BET;
     }
     if (sameas(margv[1], "P")) {
          type = PLACE_BET;
     }
     if (sameas(margv[1], "S")) {
          type = SHOW_BET;
     }
     if (sameas(margv[1], "PR")) {
          type = PERFECTA;
     }
     if (sameas(margv[1], "TRK")) {
          type = TRIFECTA_KEY;
     }
     if (sameas(margv[1], "QN")) {
          type = QUINIELA;
     }
     if (sameas(margv[1], "QB")) {
          type = QUINIELA_BOX;
     }
     if (sameas(margv[1], "TRI")) {
          type = TRIFECTA;
     }
     if (sameas(margv[1], "TRB")) {
          type = TRIFECTA_BOX;
     }
     if (type == -1) {
          prfmsg(INVQBT, margv[1]);
          return;
     }
     amount = atol(margv[2]);
     if (sys.use_credits && !rtstcrd(amount+sys.reserve)) {
          prfmsg(NOTNUFC, l2as(sys.reserve));
          return;
     }
     if (amount > sys.max_bet) {
          prfmsg(BETLIMI, l2as(sys.max_bet));
          return;
     }
     if (amount <= 0L) {
          prfmsg(BETCLSS);
          return;
     }
     picks[0] = NO_PICK;
     picks[1] = NO_PICK;
     picks[2] = NO_PICK;
     picks[3] = NO_PICK;
     picks[4] = NO_PICK;
     picks[5] = NO_PICK;
     if (margc > 9) {
          prfmsg(TOOMH);
          return;
     }
     count = 0;
     for (word = 3 ; word < margc ; word++) {
          count++;
          picks[word-3] = atol(margv[word]);
          if (picks[word-3] < 0 || picks[word-3] > FIELD-1) {
               prfmsg(INVHNUM, picks[word-3]);
               return;
          }
     }
     if (type == WIN_BET && count != 1) {
          prfmsg(BADWIN);
          return;
     }
     if (type == PLACE_BET && count != 1) {
          prfmsg(BADPLA);
          return;
     }
     if (type == SHOW_BET && count != 1) {
          prfmsg(BADSHO);
          return;
     }
     if (type == PERFECTA && count != 2) {
          prfmsg(BADPER);
          return;
     }
     if (type == TRIFECTA_KEY && count < 3) {
          prfmsg(BADTRK);
          return;
     }
     if (type == QUINIELA && count != 2) {
          prfmsg(BADQUN);
          return;
     }
     if (type == QUINIELA_BOX && count < 3) {
          prfmsg(BADQBX);
          return;
     }
     if (type == TRIFECTA && count != 3) {
          prfmsg(BADTRI);
          return;
     }
     if (type == TRIFECTA_BOX && count < 3) {
          prfmsg(BADTRB);
          return;
     }
     setbtv(bet_file);
     setmem(&bet, sizeof(struct bet), 0);
     strcpy(bet.name, usaptr->userid);
     cur->wagered += amount;
     set_percent(cur);
     bet.amount = amount;
     bet.race = sys.race;
     bet.type = type;
     bet.horse[0] = picks[0];
     bet.horse[1] = picks[1];
     bet.horse[2] = picks[2];
     bet.horse[3] = picks[3];
     bet.horse[4] = picks[4];
     bet.horse[5] = picks[5];
     insbtv(&bet);
     if (log_bets) {
          log_bet(bet.name, bet.amount, bet.type);
     }
     if (sys.use_credits == 1) {
          rdedcrd(bet.amount, 0);
     }
     sys.bets++;
     sys.wagered += bet.amount;
     cur->bets[sys.race-1]++;
     move_odds();
     races[sys.race-1].is_changed = 1;
     prfmsg(QIKTAK);
}

/* Print the projected quiniela payouts without ANSI positioning. */
void show_quick_odds(void)
{
     long pays;                     /* Projected payoff for the current horse pair. */
     int race;                      /* Race used in the projected payout table. */
     int i, j;

     race = sys.race-1;
     prfmsg(TOPSCR);
     prfmsg(QUIODDS);
     for (i = 0 ; i < FIELD ; i++) {
          prfmsg(QUIODDN, entries[race][i].name, i);
          for (j = 0 ; j < FIELD ; j++) {
               if (j == i) {
                    prfmsg(QUINOD);
               }
               else {
                    pays = 0L;
                    pays = entries[race][i].odds*100/entries[race][i].odds_to;
                    pays = pays*(entries[race][j].odds*100/entries[race][j].odds_to);
                    pays = pays/3L;
                    pays = pays/300L;
                    pays *= 2;
                    pays = pays/8L;
                    pays += 30L;
                    pays = pays-pays*(long)sys.house_cut/100L;
                    pays = pays/10L;
                    if (pays > 99L) {
                         pays = 99L;
                    }
                    prfmsg(QUIAOD, pays);
               }
          }
          prfmsg(QUIEND);
     }
     prfmsg(TOPRES);
}

/* Find the entered horse's race by name, returning -1 on a miss. */
int race_of(char *name)
{
     int race;                      /* Race card searched for the horse. */
     int i;

     for (race = 0 ; race < RACES ; race++) {
          for (i = 0 ; i < FIELD ; i++) {
               if (sameas(entries[race][i].name, name)) {
                    return race;
               }
          }
     }
     return -1;
}

/* Find a named horse's post in the selected race. */
int post_of(char *name, int race)
{
     int i;

     for (i = 0 ; i < FIELD ; i++) {
          if (sameas(entries[race][i].name, name)) {
               return i;
          }
     }
     return 0;
}

/* Send the race program as RIP terminal graphics. */
void show_rip_program(void)
{
     int race;                      /* Race card rendered by the RIP program. */

     race = cur->race;
     race--;
     prfmsg(RIPGRADR, cur->race, races[race].grade);
     prfmsg(RIPRACS, entries[race][0].name, entries[race][1].name, entries[race][2].name, entries[race][3].name,
            entries[race][4].name, entries[race][5].name, entries[race][6].name, entries[race][7].name,
            entries[race][8].name, entries[race][9].name);
     prfmsg(RIPPRNIN);
}

/* Draw one horse's past-performance rows in the RIP program. */
void show_rip_horse(int post)
{
     int i;
     int place;                     /* Recorded finishing place for the form row. */
     char *row;                     /* Text for a generated form row. */

     setbtv(horse_file);
     if (!qeqbtv(entries[cur->race-1][post].name, 0)) {
          return;
     }
     gabbtv(&horse, absbtv(), 0);
     prfmsg(RIPPRNIN);
     prfmsg(PRONAM, horse.name);
     prfmsg(PROGRD, horse.grade);
     prfmsg(PROINR, l2as(horse.starts), l2as(horse.wins), l2as(horse.places), l2as(horse.shows),
            spr("%ld", horse.fourths));
     outprf(usrnum);
     for (i = 0 ; i < FORMS ; i++) {
          row = rip_number(i*10+280);
          prfmsg(PRODAT, row, horse.date[i]);
          prfmsg(PROSET, row, horse.day[i]);
          prfmsg(PRORCA, row, horse.race[i]);
          prfmsg(PROWNT, row, horse.best_time[i]);
          prfmsg(PROPST, row, horse.post[i]);
          outprf(usrnum);
          place = horse.quarter[i];
          if (place > 99) {
               place /= 100;
               prfmsg(PRO181, row, place, horse.quarter[i]-place*100);
          }
          else {
               prfmsg(PRO182, row, place);
          }
          place = horse.three_quarters[i];
          if (place > 99) {
               place /= 100;
               prfmsg(PROSR1, row, place, horse.three_quarters[i]-place*100);
          }
          else {
               prfmsg(PROSR2, row, place);
          }
          place = horse.finish[i];
          if (place > 99) {
               place /= 100;
               prfmsg(PROFN1, row, place, horse.finish[i]-place*100);
          }
          else {
               prfmsg(PROFN2, row, place);
          }
          prfmsg(PROGRA, row, horse.run_grade[i]);
          outprf(usrnum);
          prfmsg(PROACT, row, horse.seconds[i]);
          prfmsg(PROFRS, row, horse.leader[i][0], horse.leader[i][1], horse.leader[i][2]);
          outprf(usrnum);
     }
}

/* Encode a value as two base-36 digits for a RIP command. */
char *rip_number(int value)
{
     int high_digit, low_digit;     /* Base-36 quotient and remainder. */
     char digits[3];                /* Two encoded digits followed by a terminator. */

     high_digit = value/36;
     low_digit = value-high_digit*36;
     digits[0] = high_digit < 10 ? high_digit+'0' : high_digit-10+'A';
     digits[1] = low_digit < 10 ? low_digit+'0' : low_digit-10+'A';
     digits[2] = '\0';
     return spr("%s", digits);
}

/* Clear the horse's previous position in the RIP race display. */
void rip_erase(int lane, int column)
{
     int x;                         /* RIP x coordinate of the previous track position. */
     int y;                         /* RIP y coordinate of the horse's lane. */

     x = rip_x(column);
     y = lane;
     y = y*20;
     prfmlt(RIPERASE, rip_number(x), rip_number(y), rip_number(x+29), rip_number(y+18));
}

/* Draw the horse in its new position in the RIP race display. */
void rip_draw(int lane, int column)
{
     int x;                         /* RIP x coordinate of the new track position. */
     int y;                         /* RIP y coordinate of the horse's lane. */

     x = rip_x(column);
     y = lane*20;
     prfmlt(RIPWRITE, rip_number(x), rip_number(y), lane);
}

/* Convert a text track column to the corresponding RIP x coordinate. */
int rip_x(int column)
{
     long x;                        /* Scaled coordinate before conversion back to int. */

     x = column;
     x = 850L*x/100L;
     return x;
}

/* Advance the command input past leading spaces. */
void skip_spaces(void)
{
     char *text;                    /* Unconsumed input starting at the command cursor. */

     rstrin();
     for (text = input ; *text == ' ' ; text++) {
     }
     strcpy(input, text);
     parsin();
}

/* Append a ticket's payout and original wager to the payoff log. */
void log_payoff(char *name, long amount, int type, long wager)
{
     FILE *log;                     /* Output stream for the payout entry. */
     char kind[30];                 /* Wager type label stored in the log. */

     if ((log = fopen("TTIHOR.LOG", FOPAA)) == NULL) {
          return;
     }
     setmem(kind, sizeof(kind), 0);
     if (type == WIN_BET) {
          strcpy(kind, "WIN");
     }
     if (type == PLACE_BET) {
          strcpy(kind, "PLACE");
     }
     if (type == SHOW_BET) {
          strcpy(kind, "SHOW");
     }
     if (type == PERFECTA) {
          strcpy(kind, "PERFECTA");
     }
     if (type == TRIFECTA_KEY) {
          strcpy(kind, "TRIFECTA KEY");
     }
     if (type == QUINIELA) {
          strcpy(kind, "QUINIELLA");
     }
     if (type == QUINIELA_BOX) {
          strcpy(kind, "QUINIELLA BOX");
     }
     if (type == TRIFECTA) {
          strcpy(kind, "TRIFECTA");
     }
     if (type == TRIFECTA_BOX) {
          strcpy(kind, "TRIFECTA BOX");
     }
     if (type == SUPERFECTA) {
          strcpy(kind, "SUPERFECTA");
     }
     if (type == DAILY_DOUBLE) {
          strcpy(kind, "DAILY DOUBLE");
     }
     if (type == QUINIELA_DOUBLE) {
          strcpy(kind, "QUINIELLA DOUBLE");
     }
     if (type == TRI_SUPER) {
          strcpy(kind, "TRI-SUPER");
     }
     fprintf(log, "%s %s:  %s won %ld on a %s ticket for %ld.\n", ncdate(today()), nctime(now()), name, amount,
             kind, wager);
     fclose(log);
}

/* Append the bettor, amount, and wager type to the betting log. */
void log_bet(char *name, long amount, int type)
{
     FILE *log;                     /* Output stream for the wager entry. */
     char kind[30];                 /* Wager type label stored in the log. */

     if ((log = fopen("TTIHORB.LOG", FOPAA)) == NULL) {
          return;
     }
     setmem(kind, sizeof(kind), 0);
     if (type == WIN_BET) {
          strcpy(kind, "WIN");
     }
     if (type == PLACE_BET) {
          strcpy(kind, "PLACE");
     }
     if (type == SHOW_BET) {
          strcpy(kind, "SHOW");
     }
     if (type == PERFECTA) {
          strcpy(kind, "PERFECTA");
     }
     if (type == TRIFECTA_KEY) {
          strcpy(kind, "TRIFECTA KEY");
     }
     if (type == QUINIELA) {
          strcpy(kind, "QUINIELLA");
     }
     if (type == QUINIELA_BOX) {
          strcpy(kind, "QUINIELLA BOX");
     }
     if (type == TRIFECTA) {
          strcpy(kind, "TRIFECTA");
     }
     if (type == TRIFECTA_BOX) {
          strcpy(kind, "TRIFECTA BOX");
     }
     if (type == SUPERFECTA) {
          strcpy(kind, "SUPERFECTA");
     }
     if (type == DAILY_DOUBLE) {
          strcpy(kind, "DAILY DOUBLE");
     }
     if (type == QUINIELA_DOUBLE) {
          strcpy(kind, "QUINIELLA DOUBLE");
     }
     if (type == TRI_SUPER) {
          strcpy(kind, "TRI-SUPER");
     }
     fprintf(log, "%s %s:  %s bet %ld on a %s ticket.\n", ncdate(today()), nctime(now()), name, amount, kind);
     fclose(log);
}

/* Update the player's payout percentage from lifetime winnings and wagers. */
void set_percent(struct player *who)
{
     long percent;                  /* Payout ratio before the final integer assignment. */

     if (who->wagered == 0L) {
          who->percent = 0;
     }
     else {
          percent = 100L*who->won/who->wagered;
          who->percent = percent;
     }
}

/* Look up and display the requested bettor's track record. */
void show_score(void)
{
     rstrin();
     if (onsys(margv[1])) {
          prfmsg(HSCORES, othuap->userid, l2as(players[othusn].won), l2as(players[othusn].wagered),
                 players[othusn].percent);
     }
     else {
          setbtv(player_file);
          if (qeqbtv(margv[1], 0)) {
               gabbtv(&player, absbtv(), 0);
               prfmsg(HSCORES, player.name, l2as(player.won), l2as(player.wagered), player.percent);
          }
          else {
               prfmsg(USRNFND);
          }
     }
}

/* Reprint the interrupted prompt after a race warning. */
void ask_again(void)
{
     prfmsg(BETRES);
     show_credits();
     prfmsg(BETWIN);
     usrptr->substt = cur->last_state;
     if (cur->last_state != BETWIN) {
          prf("\x1B[32;45m%s", cur->answer);
          prfmsg(ENTBET);
          if (cur->last_state != ENTBET) {
               prf("\x1B[32;45m%s", l2as(cur->amount));
               prfmsg(ENTHOR);
          }
     }
}

/* Validate the selections and stake, then record the ticket and update the odds. */
void take_bet(void)
{
     if (margc == 0) {
          prfmsg(ENTBET);
          btumil(usrnum, 2);
          prfmsg(usrptr->substt = BETWIN);
          return;
     }
     if (sameas(margv[0], "X")) {
          usrptr->flags &= ~NOINJO;
          prfmsg(BETTBK, usaptr->userid, his_or_her(usaptr));
          btumil(usrnum, 150);
          send_to(TO_OTHERS);
          prf(CLEAR_SCREEN);
          list_others();
          prfmsg(usrptr->substt = TELECO);
          btupmt(usrnum, ':');
          cur->betting = 0;
          return;
     }
     cur->horse[0] = NO_PICK;
     cur->horse[1] = NO_PICK;
     cur->horse[2] = NO_PICK;
     cur->horse[3] = NO_PICK;
     cur->horse[4] = NO_PICK;
     cur->horse[5] = NO_PICK;
     skip_spaces();
     switch (cur->type) {
     case WIN_BET:
          if (margc != 1) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Enter 1 Horse!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          if (!in_range(1)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          break;
     case PLACE_BET:
          if (margc != 1) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Enter 1 Horse!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          if (!in_range(1)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          break;
     case SHOW_BET:
          if (margc != 1) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Enter 1 Horse!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          if (!in_range(1)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          break;
     case PERFECTA:
          if (margc != 2) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Enter 2 Horses!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          cur->horse[1] = atol(margv[1]);
          if (!in_range(2)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          if (!no_duplicates(2)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "No duplicate horses!");
               return;
          }
          break;
     case TRIFECTA_KEY:
          if (margc < 3) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Enter at least 3 Horses!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          cur->horse[1] = atol(margv[1]);
          cur->horse[2] = atol(margv[2]);
          if (margc >= 4) {
               cur->horse[3] = atol(margv[3]);
          }
          if (margc >= 5) {
               cur->horse[4] = atol(margv[4]);
          }
          if (margc == 6) {
               cur->horse[5] = atol(margv[5]);
          }
          if (!in_range(3)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          if (!no_duplicates(3)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "No duplicate horses!");
               return;
          }
          break;
     case QUINIELA:
          if (margc != 2) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Enter 2 Horses!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          cur->horse[1] = atol(margv[1]);
          if (!no_duplicates(2)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "No duplicate horses!");
               outprf(usrnum);
               return;
          }
          if (!in_range(2)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               outprf(usrnum);
               return;
          }
          break;
     case QUINIELA_BOX:
          if (margc < 3) {                             /* Original: not "at least 3" */
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          cur->horse[1] = atol(margv[1]);
          cur->horse[2] = atol(margv[2]);
          if (margc >= 4) {
               cur->horse[3] = atol(margv[3]);
          }
          if (margc >= 5) {
               cur->horse[4] = atol(margv[4]);
          }
          if (margc == 6) {
               cur->horse[5] = atol(margv[5]);
          }
          if (!no_duplicates(margc)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "No duplicate horses!");
               return;
          }
          if (!in_range(margc)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          break;
     case TRIFECTA:
          if (margc != 3) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Enter 3 Horses!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          cur->horse[1] = atol(margv[1]);
          cur->horse[2] = atol(margv[2]);
          if (!no_duplicates(3)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "No duplicate horses!");
               return;
          }
          if (!in_range(3)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          break;
     case TRIFECTA_BOX:
          if (margc < 3) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Enter at least 3 Horses!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          cur->horse[1] = atol(margv[1]);
          cur->horse[2] = atol(margv[2]);
          if (margc >= 4) {
               cur->horse[3] = atol(margv[3]);
          }
          if (margc >= 5) {
               cur->horse[4] = atol(margv[4]);
          }
          if (margc >= 6) {
               cur->horse[5] = atol(margv[5]);
          }
          if (!in_range(margc)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          if (!no_duplicates(margc)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "No duplicate horses!");
               return;
          }
          break;
     case SUPERFECTA:
          if (margc != 4) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Enter 4 Horses!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          cur->horse[1] = atol(margv[1]);
          cur->horse[2] = atol(margv[2]);
          cur->horse[3] = atol(margv[3]);
          if (!in_range(4)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          if (!no_duplicates(4)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "No duplicate horses!");
               return;
          }
          break;
     case DAILY_DOUBLE:
          if (margc != 2) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Enter 2 Horses!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          cur->horse[1] = atol(margv[1]);
          if (!in_range(2)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          break;
     case QUINIELA_DOUBLE:
          if (margc != 4) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Enter 4 Horses!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          cur->horse[1] = atol(margv[1]);
          cur->horse[2] = atol(margv[2]);
          cur->horse[3] = atol(margv[3]);
          if (!in_range(4)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          if (!pairs_differ()) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "No duplicate horses!");
               return;
          }
          break;
     case TRI_SUPER:
          if (margc != 6) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Enter 6 Horses!");
               return;
          }
          cur->horse[0] = atol(margv[0]);
          cur->horse[1] = atol(margv[1]);
          cur->horse[2] = atol(margv[2]);
          cur->horse[3] = atol(margv[3]);
          cur->horse[4] = atol(margv[4]);
          cur->horse[5] = atol(margv[5]);
          if (!in_range(6)) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "Horse(s) out of range!");
               return;
          }
          if (!triples_differ()) {
               cur->last_state = usrptr->substt;
               prfmsg(usrptr->substt = WARNIN, "No duplicate horses!");
               outprf(usrnum);
               return;
          }
          break;
     }
     setbtv(bet_file);
     setmem(&bet, sizeof(struct bet), 0);
     strcpy(bet.name, usaptr->userid);
     bet.amount = cur->amount;
     bet.race = cur->race;
     bet.type = cur->type;
     cur->wagered += cur->amount;
     set_percent(cur);
     if (bet.type == DAILY_DOUBLE || bet.type == QUINIELA_DOUBLE || bet.type == TRI_SUPER) {
          bet.race++;              /* paid after the next race                 */
     }
     bet.horse[0] = cur->horse[0];
     bet.horse[1] = cur->horse[1];
     bet.horse[2] = cur->horse[2];
     bet.horse[3] = cur->horse[3];
     bet.horse[4] = cur->horse[4];
     bet.horse[5] = cur->horse[5];
     insbtv(&bet);
     if (log_bets) {
          log_bet(bet.name, bet.amount, bet.type);
     }
     if (sys.use_credits == 1) {
          rdedcrd(bet.amount, 0);
     }
     sys.bets++;
     sys.wagered += bet.amount;
     if (!cur->rip) {
          prfmsg(ENTHOR);
          prfmsg(ENTBET);
     }
     else {
          prfmsg(BETTAKN);
     }
     show_credits();
     btumil(usrnum, 2);
     prfmsg(usrptr->substt = BETWIN);
     cur->bets[cur->race-1]++;
     move_odds();
     races[bet.race-1].is_changed = 1;
}

/* Finish entering the module and show the initial track prompt. */
void enter_track(void)
{
     int minutes;                   /* Minutes until post time shown on entry. */

     btumil(usrnum, 150);
     prfmsg(GOTHER, usaptr->userid);
     send_to(TO_OTHERS);
     show_welcome();
     minutes = (sys.race_time-time(NULL))/60L+1;
     prfmsg(HELLOH, bbsttl, sys.race, sys.day, minutes);
     list_others();
     prfmsg(usrptr->substt = TELECO);
     btupmt(usrnum, ':');
     cur->returning = 1;
     cur->betting = 0;
     cur->rip = 0;
     if (samein("/RIP", languages[clingo]->name)) {
          cur->rip = 1;
     }
}
