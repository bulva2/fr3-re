/* Original names and file unknown (names are addresses). */

extern int (*data_8ca200[])(void);
extern int (*data_8ca220[])(void);
extern int (*get_parent_table_8ca160[])(void);
extern int (*data_8ca2a0[])(void);
extern int (*get_first_child_table_8ca2c0[])(void);
extern int (*data_8ca1c0[])(void);
extern int (*get_child_succ_table_8ca120[])(void);
extern int (*data_8ca280[])(void);
extern int (*get_child_pred_table_8ca140[])(void);
extern int (*data_8ca1e0[])(void);
extern int (*data_8ca260[])(void);
extern int (*data_8ca240[])(void);
extern int (*data_8ca180[])(void);
extern int (*data_8ca060[])(void);
extern int (*data_8ca080[])(void);
extern int (*data_8ca0a0[])(void);
extern int (*data_8ca0c0[])(void);
extern int (*data_8ca0e0[])(void);
extern int (*data_8ca100[])(void);
extern int (*data_8ca1a0[])(void);

// FUNCTION: 0x481a80
int func_481a80(void)
{
}

// FUNCTION: 0x481a90
int func_481a90(void)
{
	return 0;
}

// FUNCTION: 0x481aa0
void func_481aa0(void)
{
	int i;

	for (i = 0; i < 8; i++)
	{
		data_8ca1a0[i] = func_481a80;
		data_8ca200[i] = func_481a90;
		data_8ca220[i] = func_481a80;
		get_parent_table_8ca160[i] = func_481a90;
		data_8ca2a0[i] = func_481a80;
		get_first_child_table_8ca2c0[i] = func_481a90;
		data_8ca1c0[i] = func_481a80;
		get_child_succ_table_8ca120[i] = func_481a90;
		data_8ca280[i] = func_481a80;
		get_child_pred_table_8ca140[i] = func_481a90;
		data_8ca1e0[i] = func_481a80;
		data_8ca260[i] = func_481a90;
		data_8ca240[i] = func_481a80;
		data_8ca180[i] = func_481a90;
		data_8ca060[i] = func_481a80;
		data_8ca080[i] = func_481a90;
		data_8ca0a0[i] = func_481a80;
		data_8ca0c0[i] = func_481a90;
		data_8ca0e0[i] = func_481a80;
		data_8ca100[i] = func_481a90;
	}
}
