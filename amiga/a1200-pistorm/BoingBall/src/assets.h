#ifndef ASSETS_H
#define ASSETS_H
typedef struct { int w, h; unsigned int len; const unsigned char *rle; } Mask;
extern const Mask t_title;
extern const Mask t_lsn;
extern const Mask t_motto;
extern const Mask t_years;
extern const Mask t_sub;
#endif
