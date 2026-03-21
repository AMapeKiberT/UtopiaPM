#ifndef UPM_INIT_DIRS_H
#define UPM_INIT_DIRS_H
#define _(STRING) gettext(STRING)

/* Returns current username. Do NOT free — points into passwd struct. */
const char *whoami(void);

/* Return codes:
 * 0 - OK
 * 1 - error
 * 2 - user is root  */
int  init_dirs(void);
bool check_for_existence(const char *path);

#endif /* UPM_INIT_DIRS_H */
