H='\thighscores = selected_track_data->highscores + car_group;\n'; assert H in b
G='\tsafe_swprintf(text, 128, L"%s : %s", get_text(0x381), get_text(car_group_info[car_group].car_group_enum));\n'; assert G in b
C='\tcolour.r = 0xcc;\n\tcolour.g = 0xcc;\n\tcolour.b = 0xcc;\n\tcolour.a = 0xff;\n'
I='\t\tHIGHSCORE_ITEM *item = &highscores->items[i];\n\n'; assert I in b
D='\tui_object_destroy_list_items(name_list);\n\tui_object_destroy_list_items(car_list);\n\tui_object_destroy_list_items(time_list);\n'; assert D in b
L=''.join('\t%s = get_ui_object(track_high_score_area, L"%s");\n'%x for x in (('name_list','NAME_LIST'),('car_list','CAR_LIST'),('time_list','TIME_LIST')))
assert L in b
ch=[(H,['\thighscores = &selected_track_data->highscores[car_group];\n','\thighscores = selected_track_data->highscores;\n\thighscores += car_group;\n','\tdata = selected_track_data;\n\thighscores = &data->highscores[car_group];\n','\thighscores = (TRACK_HIGHSCORES *)((unsigned int)selected_track_data->highscores + car_group * sizeof(TRACK_HIGHSCORES));\n']),
(G,['\ttext_enum = car_group_info[car_group].car_group_enum;\n'+G.replace('car_group_info[car_group].car_group_enum','text_enum'),'\tgroup_name = get_text(car_group_info[car_group].car_group_enum);\n\tsafe_swprintf(text, 128, L"%s : %s", get_text(0x381), group_name);\n','\ttitle_text = get_text(0x381);\n\tsafe_swprintf(text, 128, L"%s : %s", title_text, get_text(car_group_info[car_group].car_group_enum));\n','\ttitle_text = get_text(0x381);\n\tgroup_name = get_text(car_group_info[car_group].car_group_enum);\n\tsafe_swprintf(text, 128, L"%s : %s", title_text, group_name);\n']),
(C,[]),(L+D,['\tname_list = get_ui_object(track_high_score_area, L"NAME_LIST");\n\tui_object_destroy_list_items(name_list);\n\tcar_list = get_ui_object(track_high_score_area, L"CAR_LIST");\n\tui_object_destroy_list_items(car_list);\n\ttime_list = get_ui_object(track_high_score_area, L"TIME_LIST");\n\tui_object_destroy_list_items(time_list);\n',L+C+D]),(I,['\t\tHIGHSCORE_ITEM *item;\n\n\t\titem = &highscores->items[i];\n','\t\tHIGHSCORE_ITEM *item;\n\n\t\titem = &selected_track_data->highscores[car_group].items[i];\n'])]
ch=[c for c in ch if c[1]]
ch[2]=(L+D,ch[2][1][:1])
ex={'data':'DATABASE_TRACK *','text_enum':'int ','group_name':'wchar_t *','title_text':'wchar_t *'}

H2='\tcar_group_type = car_group;\n'
o=ch[0][0]; c0=ch[0][1]
ch[0]=(o,c0+[H2+x.replace('car_group','car_group_type') for x in [o]+c0[:3]]+['\ttrack_highscores = selected_track_data->highscores;\n\thighscores = &track_highscores[car_group];\n'])
g=ch[1]; ch[1]=(g[0],g[1]+[g[0].replace('car_group_info[car_group]','car_group_info[car_group_type]')] if 0 else g[1]+['\tgroup_info = &car_group_info[car_group];\n'+g[0].replace('car_group_info[car_group].','group_info->')])
ex.update({'car_group_type':'int ','track_highscores':'TRACK_HIGHSCORES *','group_info':'CAR_GROUP_INFO *'})

