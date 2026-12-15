
enum {
	MENUTYPE_NORMAL	= 0
};


#ifdef __cplusplus
extern "C" {
#endif

BOOL sysmenu_create(void);
void sysmenu_destroy(void);
void sysmenu_togglemute(void);

BOOL sysmenu_menuopen(UINT menutype, int x, int y);

void keymode_change(int type);

#ifdef __cplusplus
}
#endif

