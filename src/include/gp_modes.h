/* Setting up the rules of each game mode, called by gameplay.c. Header name is ours. */
#ifndef GP_MODES_H
#define GP_MODES_H

extern void initialise_duel_gameplay(void);
extern void initialise_driving_skills_gameplay(float unused1, float unused2);
extern void initialise_elimination_gameplay(void);
extern void initialise_overtake_gameplay(void);
extern void initialise_raceline_gameplay(void);
extern void initialise_racing(int boost);
extern void initialise_seconds_out_gameplay(void);
extern void initialise_timeattack_gameplay(void);

#endif
