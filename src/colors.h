static int color_set,c_sprite,c_special,c_last,c_firststudy,c_end;
static int c_order(int i) {
  if(i<c_special || i>=c_end)return i;
  int n=c_end-c_firststudy;
  return i<c_special+n?c_firststudy+i-c_special:i-n;
}
static const struct { const char *name; u32 c[5]; } c_theme[] = {
  {"Rosewater",{0x461a36,0xb72c50,0xf35a79,0xffa39e,0xffedca}}, {"Apricot",{0x923051,0xef5b53,0xff924d,0xffd383,0xfff5e1}},
  {"Honey",{0x522019,0xb14c10,0xf78f00,0xffcc20,0xffef8b}}, {"Lemonade",{0x72773b,0xbeca55,0xfae838,0xfff384,0xfffae6}},
  {"Orchard",{0x143438,0x12764b,0x6ea839,0xb0d84e,0xfdf1a8}}, {"Mint",{0x123642,0x23655b,0x34b885,0x9be1af,0xeafada}},
  {"Tide pool",{0x162e48,0x056a83,0x1ebac0,0x7de0ca,0xfaefd5}}, {"Lagoon",{0x08184b,0x30439d,0x238bd7,0x31dbe7,0xecfff7}},
  {"Bluebird",{0x11265e,0x1b4ab4,0x008bdf,0x85ceee,0xfff3de}}, {"Iris",{0x221248,0x40389d,0x8667f0,0xc4acf8,0xedecff}},
  {"Orchid",{0x300d4e,0x790f98,0xbb37bd,0xe885ca,0xffd8ca}}, {"Bubblegum",{0x461066,0xbb3c9d,0xfe70a3,0xffb1c2,0xffebce}},
  {"Sandstone",{0x271f2c,0x7f423a,0xc36b45,0xe5ad72,0xffe6bc}}, {"Sepia",{0x200f10,0x473026,0x945d39,0xc49d6b,0xf5eacd}},
  {"Graphite",{0x111216,0x414048,0x7f8088,0xc1c3c7,0xf6f6f4}}, {"Glacier",{0x12364e,0x536791,0x8fb0c5,0xc6ebef,0xedfffc}},
  {"Rose gold",{0x5a3033,0xd28675,0xffedc3,0xa85144,0xf1b9a6}}, {"Brass",{0x643211,0xc58334,0xfff8c4,0x845012,0xfac95f}},
  {"Chrome",{0x33415b,0xbac9dd,0xffffff,0x4a536a,0xe3f5fc}}, {"Bronze",{0x3f2316,0x815538,0xffbf7f,0x683c28,0xeda369}},
  {"Sakura",{0x233551,0x806482,0xf38b9c,0xffced3,0xfff8e6}}, {"Summer beach",{0x0a4772,0x18b1c8,0x88e4d6,0xffd690,0xff755f}},
  {"Maple",{0x38172c,0xa52d30,0xdf5823,0xfba02a,0xffea98}}, {"Winter dusk",{0x162339,0x385477,0x8992b2,0xf5c0b9,0xfff3e2}},
  {"Dawn",{0x2b2157,0x865584,0xef8095,0xffbc97,0xffecd3}}, {"Sunset",{0x2d165f,0x983993,0xe53a77,0xff753d,0xffcf54}},
  {"Aurora",{0x051533,0x253670,0x993ecd,0x09d1b3,0xabffc3}}, {"Nightfall",{0x100e34,0x323664,0x6560aa,0xb28acf,0xf3becb}},
  {"Jellyfish",{0x100d5e,0x4025bc,0xa947e5,0x32b2fc,0x9dffef}}, {"Arcade",{0x17245c,0x03d6c2,0xfeec3e,0xff335f,0xa637e3}},
  {"Sorbet",{0xdb5973,0xff9898,0xffde8e,0x9cd89a,0x509fa3}}, {"Koi",{0x171e30,0x156761,0xe6dab6,0xff8c40,0xbc241d}},
};
static void c_add(u32 c, const char *name) { Color a = {c}; u_copy(a.name, sizeof a.name, name), lib_add(LB_COLOR, &a); }
static u32 c_at(const u32 *c, int n, int i, int m) { int t = i * (n - 1), j = MIN(n - 2, t / m); return mix(HX(c[j]), HX(c[j + 1]), (t - j * m) * 255 / m); }
static int l_splice(int,int,int);
static void c_studies(void) {
  static const struct { const char *group,*name,*labels; int step; u32 c[32]; } kit[]={
    {"Landscape/Highlands","Alpine dawn","Sky|Cloud|Range|Snow|Spruce|Meadow|Tarn|Alpenglow",4,
      {0x3d537e,0x6790bf,0xc9bed2,0xffdfc2,0x8d7798,0xc592a0,0xf7beab,0xfff2cf,
       0x39425f,0x5c6587,0x8b86a3,0xb5adbe,0x4c5b79,0x859cb8,0xbbcde0,0xfffbf1,
       0x112e37,0x21484b,0x496a5e,0x93a671,0x4c4b46,0x827048,0xbda65e,0xf4da83,
       0x1d4059,0x376884,0x73a0b1,0xc5d8d9,0x793b50,0xb25453,0xeb875d,0xffc975}},
    {"Landscape/Highlands","Glacier noon","Sky|Cloud|Ridge|Ice|Juniper|Moraine|Lake|Lichen",4,
      {0x155689,0x328cc0,0x7bbfe1,0xcce9ed,0x8c94a6,0xa5b9ca,0xd8e1e4,0xfffff7,
       0x244661,0x426883,0x6598b8,0xabc5ce,0x376e90,0x62adc2,0xa8dedd,0xebfdfb,
       0x112d35,0x1b4f48,0x467654,0x8eaa64,0x373544,0x665a5c,0xa58c78,0xdbc5a5,
       0x094059,0x096d83,0x29a7ab,0x80dacc,0x5a482c,0x927025,0xd5a438,0xf8da67}},
    {"Landscape/Highlands","Winter pass","Sky|Lilac cloud|Peak|Snowdrift|Pine|Birch|Ice|Lamplight",4,
      {0x20294f,0x465982,0x827fa1,0xc8b6db,0x615882,0x987d9d,0xe0a8b6,0xffdae0,
       0x332949,0x414473,0x666d9e,0x9a9cc1,0x4d6098,0x8399cb,0xb6cfec,0xf1f2ff,
       0x101831,0x1b3049,0x33506a,0x638398,0x402634,0x664c64,0xaa7c7d,0xc9b0b2,
       0x223b65,0x416c92,0x7ba9bf,0xb6e0e7,0x783748,0xb55644,0xf8984d,0xffe79c}},
    {"Landscape/Woodland","Bluebell wood","Sky|Mist|Clearing|Oak bark|Beech|Fern|Bluebell|Sunbeam",4,
      {0x33557c,0x6195ba,0x9ad1db,0xe1f5e1,0x6d8786,0xa4b5a1,0xd0d9ae,0xfffad6,
       0x295054,0x447565,0x78a574,0xc9de7c,0x2f2833,0x5c4442,0x936953,0xc7a27a,
       0x102d34,0x165042,0x37784a,0x83ac46,0x435331,0x77922e,0xaec74b,0xe5ed84,
       0x272168,0x4742a8,0x7871d9,0xc1acf5,0x77552a,0xb88628,0xf0bf45,0xfff1a0}},
    {"Landscape/Woodland","Rain canopy","Sky|Cloud|Haze|Wet bark|Palm|New leaf|Cascade|Ginger",4,
      {0x356277,0x649899,0xa6c5b4,0xe5ead0,0x5e797f,0x8ea8a7,0xc2d6ca,0xfaf8e6,
       0x10414b,0x2e6657,0x45837f,0x86b2a0,0x271e28,0x493238,0x774e43,0xb4855e,
       0x081f29,0x0b3b39,0x155d46,0x368756,0x274821,0x507722,0x90b432,0xd3de63,
       0x133345,0x12667a,0x369796,0x96d9c9,0x6f1e32,0xbb3038,0xf76e38,0xffb94f}},
    {"Landscape/Woodland","October trail","Sky|Cloud|Hills|Trail|Hemlock|Maple|Creek|Aspen",4,
      {0x386786,0x749caa,0xb5cac3,0xf7e3bf,0x8c7b79,0xb29b90,0xe9c7a5,0xfff0d0,
       0x504659,0x826275,0xa98989,0xe1b99c,0x402b32,0x774735,0xb8774e,0xe4b877,
       0x152c36,0x324938,0x5f672e,0xa49239,0x691d32,0xb13625,0xe6661d,0xf79d33,
       0x233c50,0x446878,0x809897,0xcbd1be,0x723813,0xae6410,0xe9ad19,0xffe273}},
    {"Landscape/Water","Tidal pools","Sky|Spray|Headland|Granite|Kelp|Sand|Lagoon|Sea stars",4,
      {0x186cac,0x48a8d7,0x9adce8,0xdef1eb,0x7298af,0xa3bed0,0xcde4df,0xfffefa,
       0x28465a,0x416e7c,0x74a6a9,0xb4cfc0,0x302d42,0x5f5760,0x9e897d,0xd9be9d,
       0x244338,0x3f7035,0x7ba73a,0xbfd960,0x7c523e,0xb88158,0xe9b875,0xf9e2b3,
       0x064054,0x00787c,0x11b3ac,0x79e4c8,0x742039,0xbf3a45,0xf66b54,0xffa56c}},
    {"Landscape/Water","Marsh light","Sky|Cloud|Willow|Reeds|Sedge|Rush tips|Channel|Reflection",4,
      {0x606a8f,0x9a94af,0xe7b4ac,0xffdaaa,0x93728c,0xd5898e,0xffac84,0xfff0b5,
       0x2f3542,0x414d56,0x676f6d,0xa39882,0x392632,0x69413c,0xa06543,0xdba368,
       0x2b3530,0x525832,0x828242,0xbdb454,0x80502e,0xb67e35,0xe4ab4d,0xf6d98a,
       0x302e50,0x514971,0x79769e,0xcf9c9c,0x7c364a,0xc45545,0xff8750,0xffd470}},
    {"Landscape/Water","Storm surf","Sky|Storm cloud|Cape|Basalt|Gorse|Cliff grass|Ocean|Foam",4,
      {0x263952,0x3f5a70,0x7191a0,0xc1d5cf,0x394055,0x677481,0xa2afb3,0xe3e5d9,
       0x233643,0x395358,0x5c7270,0x829189,0x161c27,0x30303c,0x574f57,0x8b7877,
       0x25312d,0x45492b,0x707032,0xa5a348,0x5b4433,0x8f6a38,0xc99132,0xf1c95e,
       0x0c2a41,0x154458,0x1f7079,0x4fa39f,0x497a8b,0x77aeb1,0xb4ded5,0xf2fff0}},
    {"Landscape/Open country","Prairie wind","Sky|Cumulus|Bluff|Dust|Cottonwood|Wheat|Sage|Poppy",4,
      {0x305987,0x568cb1,0x8ec2cc,0xe8e3ce,0x7d87a5,0xafb2bf,0xe0d6c5,0xfff8dc,
       0x4d4e61,0x726980,0x99818b,0xcda497,0x784331,0xa86f45,0xdc9d5a,0xfbd896,
       0x263435,0x434f2d,0x6d722d,0xa69830,0x80552a,0xb68123,0xe5b936,0xffeb89,
       0x434f49,0x677c61,0x9caa78,0xd4d893,0x702333,0xb23728,0xec5924,0xff9952}},
    {"Landscape/Open country","Sandstone sun","Sky|Cloud|Mesa|Red rock|Cactus|Dune|Sage|Ochre",4,
      {0x264e85,0x447fab,0x84b8c3,0xe5d8bd,0x9c8091,0xd3a090,0xffc795,0xfff0bf,
       0x683549,0x985051,0xc77a62,0xf5ac73,0x4b2135,0x91352a,0xcd541f,0xf88c42,
       0x14333a,0x285745,0x557a41,0x98a649,0x935038,0xc98048,0xf2b560,0xffdf91,
       0x43434b,0x696861,0x989977,0xd1c592,0x702c25,0xad5015,0xdd8114,0xffb927}},
    {"Landscape/Open country","Moonlit dunes","Sky|Thin cloud|Ridge|Rock|Sage|Sand|Salt lake|Moon",4,
      {0x090f2a,0x19244e,0x384678,0x806995,0x303052,0x584779,0x906ea2,0xd99eba,
       0x1f1d42,0x332f61,0x514487,0x976292,0x1b132e,0x382043,0x653653,0xa66169,
       0x0f1f31,0x203944,0x365a59,0x647764,0x4f2c55,0x815075,0xbe7986,0xedac93,
       0x09305a,0x21547a,0x398da1,0x7bc7c8,0x54679f,0x929ddd,0xbfd8f7,0xfff3d9}},
    {"Painting","Pigment box","Ivory black|Raw umber|Burnt umber|Burnt sienna|Raw sienna|Yellow ochre|Buff titanium|Titanium white|Alizarin crimson|Cadmium red|Vermilion|Cadmium orange|Indian yellow|Cadmium yellow|Hansa yellow|Lemon yellow|Dioxazine violet|Ultramarine blue|Cobalt blue|Cerulean blue|Phthalo blue|Cobalt teal|Viridian|Phthalo green|Indigo|Payne's grey|Terre verte|Sap green|Olive green|Cadmium green|Quinacridone rose|Potter's pink",1,
      {0x211f22,0x554034,0x633328,0xa84e31,0xb67636,0xd59b3c,0xe8d6b9,0xfffdf6,
       0x841f3d,0xc32d32,0xe34828,0xef6721,0xf39817,0xffb91c,0xffdb18,0xf8e930,
       0x452677,0x2c3b91,0x2a63aa,0x2690c9,0x065788,0x16a4a1,0x147056,0x074439,
       0x192e4d,0x384959,0x557256,0x5b7d2f,0x787029,0x6caf38,0xc72b68,0xc8807c}},
    {"Painting","Limited oils","Ivory black|Oxide red|Yellow ochre",8,
      {0x211e26,0x393540,0x52505b,0x74727a,0x939497,0xb7b9b6,0xdeded4,0xf7f6e9,
       0x381e22,0x62292a,0x96342d,0xc14b36,0xdc765c,0xeca489,0xf5c9b1,0xf9e9d9,
       0x362921,0x654527,0x95602b,0xc28835,0xdaa653,0xeac580,0xf5deac,0xfff2bf}},
    {"Painting","Watercolour","Prussian blue|Rose madder|Aureolin",8,
      {0x132f4c,0x164b6c,0x176790,0x3889ad,0x65abc7,0x96c9d9,0xc1e0e6,0xe7f4f1,
       0x852344,0xb33456,0xd75369,0xe47785,0xec97a0,0xf2b5b4,0xf8d0c9,0xfce9e0,
       0x7a4519,0xa5650f,0xc3840d,0xdd9f0f,0xebbc23,0xf4d456,0xfae888,0xfff9db}},
    {"Painting","Gouache","Violet grey|Malachite|Tangerine",8,
      {0x251c38,0x403654,0x635475,0x807493,0xa796b3,0xc7b6cb,0xdfd6e1,0xf7eff2,
       0x0f3136,0x17544c,0x20785d,0x43a171,0x76c389,0xa3d89b,0xc8e7b5,0xebf7d9,
       0x561e33,0x90253a,0xc63532,0xeb5525,0xf47f3d,0xfca65d,0xffd093,0xffefd0}},
    {"Painting/Studies","Portrait light","Cool skin|Warm skin|Deep skin",8,
      {0x472c42,0x794157,0xa9606c,0xcb8484,0xde9d97,0xf0baac,0xffdbc2,0xfff0d9,
       0x462531,0x723631,0x97472b,0xb95f33,0xd58449,0xeaa364,0xf5c58d,0xffe6ba,
       0x201725,0x381e2c,0x5a2931,0x853f40,0x9d523b,0xb97352,0xd2926b,0xf1bc8c}},
    {"Painting/Studies","Blue grisaille","Grisaille",8,
      {0x171e2c,0x2b394b,0x475a70,0x647e94,0x83a0b5,0xa7becb,0xcbdadd,0xf1f4ec}},
    {"Painting/Studies","Umber wash","Wash",8,
      {0x281a23,0x482b2a,0x6b4132,0x905a3b,0xb77749,0xd79b61,0xe9c08d,0xfbe8c1}},
    {"Pixel/Tiles","Fern ruins 16","Slate|Moss|Pond|Treasure",4,
      {0x17162c,0x454566,0x9395ad,0xe7e7dc,0x163436,0x216f44,0x7cb33e,0xccf261,
       0x193e5e,0x167c97,0x34cfc4,0xacffdb,0x4c2936,0xa65037,0xef9933,0xffee81}},
    {"Pixel/Tiles","Pearl reef 16","Cave|Water|Coral|Sand",4,
      {0x100d2d,0x3d3277,0x8e7acb,0xf7dfff,0x053456,0x0769a6,0x14c5d1,0x89ffe2,
       0x631947,0xc33159,0xf77065,0xffb797,0x392339,0x80503c,0xe3a456,0xfff6b2}},
    {"Pixel/Tiles","Ember mine 16","Stone|Lava|Copper|Crystal",4,
      {0x160f21,0x4e4364,0x7b6584,0xc6adbf,0x731732,0xd33423,0xff840c,0xfff251,
       0x502836,0x904542,0xc57849,0xf3c376,0x173651,0x276e8e,0x3cbfb0,0xbcfff1}},
    {"Pixel/Tiles","Night market 16","Street|Sign|Lantern|Awning",4,
      {0x100f24,0x473471,0x7869b7,0xcabdfb,0x1a3867,0x0e77b7,0x21d7d3,0xaeffe0,
       0x6d213e,0xc94d38,0xff9d22,0xfff290,0x491957,0x9e2889,0xf35dbd,0xffc9e8}},
    {"Pixel/Duos","Ink and mint 8","Ink|Mint",4,
      {0x131322,0x3c3c5c,0x77739c,0xd9c9db,0x123940,0x1e786c,0x59c789,0xe4ffb5}},
    {"Pixel/Duos","Plum and gold 8","Plum|Gold",4,
      {0x1c102b,0x552964,0xae52a0,0xf0b2cc,0x61202f,0xb6492c,0xf5962a,0xfff19b}},
    {"Animation/Cels","Daylight cel","Ink|Pearl skin|Umber skin|Hair|Coat|Scarf",4,
      {0x1c1b31,0x565773,0xa7b5c4,0xfffdef,0xad505a,0xdb8073,0xffb28a,0xffedcc,
       0x482439,0x894233,0xc2754d,0xdfad8e,0x381b2d,0x763431,0xb86539,0xf3ab53,
       0x17335f,0x1666a3,0x2eace0,0x9bebfa,0x842347,0xd82f45,0xff6849,0xffc957}},
    {"Animation/Cels","Sunset cel","Ink|Pearl skin|Umber skin|Hair|Coat|Scarf",4,
      {0x231633,0x66506e,0xbc9196,0xfff1c1,0xa13559,0xe86657,0xff9f76,0xffdf8d,
       0x481b35,0x933333,0xd96334,0xeaa05d,0x35162f,0x7b2737,0xc95526,0xff9528,
       0x292455,0x534a9a,0x9288cc,0xe8b7d6,0x7e1649,0xd62444,0xff6626,0xffbf28}},
    {"Animation/Cels","Moonlight cel","Ink|Pearl skin|Umber skin|Hair|Coat|Scarf",4,
      {0x090e28,0x343b70,0x6987bb,0xcbf8ff,0x633562,0x9d6093,0xd795b0,0xf2d0df,
       0x2e1a43,0x65334b,0x995676,0xc58182,0x1d1735,0x46305c,0x88517e,0xc778a2,
       0x121e48,0x1a4c87,0x2489be,0x6addf3,0x4f194d,0x97205e,0xe74073,0xff8990}},
    {"Animation/Cels","Stage cel","Ink|Pearl skin|Umber skin|Hair|Coat|Scarf",4,
      {0x110e26,0x442965,0xb675bd,0xfff1fb,0x984575,0xde7c90,0xffb69b,0xfff3ad,
       0x3c1444,0x862c61,0xd15467,0xfca175,0x2a123b,0x6e1954,0xb23680,0xfb86b0,
       0x24166b,0x5232cd,0x4e90ef,0x74fafa,0x80144e,0xcf184b,0xfc5b46,0xffca34}},
    {"Animation/Effects","Flame 8","Flame",8,
      {0x340e2e,0x6c1736,0xad222a,0xe94414,0xfc7716,0xffbe17,0xfff072,0xfffff2}},
    {"Animation/Effects","Arc spark 8","Spark",8,
      {0x160d37,0x361a72,0x5634c0,0x495eff,0x1e9cfc,0x22d9fb,0x92fff4,0xf6fffa}},
  };
  static const char *const tones[]={" shade"," base"," light"," glint"};
  FR(s,LEN(kit)) {
    const char *row=kit[s].labels;
    int step=kit[s].step,n=step,at=L.n[LB_COLOR];
    for(const char *p=row;*p;p++)if(*p=='|')n+=step;
    int set=set_new(LB_COLOR,kit[s].group,kit[s].name,0);
    if(set<0)return;
    if(!l_splice(set,at,n)) { L.ns--;return; }
    for(int j=0;j<n;j+=step) {
      int len=(int)strcspn(row,"|");
      FR(i,step) {
        Color *x=L.color+at+j+i;
        x->c=HX(kit[s].c[j+i]);
        if(step==8)snprintf(x->name,sizeof x->name,"%.*s %d",len,row,i+1);
        else snprintf(x->name,sizeof x->name,"%.*s%s",len,row,step==1?"":tones[i]);
      }
      row+=len+1;
    }
  }
}
static void colors_init(void) {
  static const struct { u32 c; const char *name; } start[] = {
    {0x000000,"Black"},{0x6a7481,"Slate"},{0xe63642,"Red"},{0xff832b,"Orange"},{0xffd327,"Yellow"},{0x43b649,"Green"},{0x00b8c4,"Turquoise"},{0x287add,"Blue"},{0x8650ce,"Violet"},{0xec5198,"Pink"},
    {0xffffff,"White"},{0xcbd3db,"Silver"},{0x6c3729,"Cocoa"},{0xc37d55,"Sienna"},{0xf7bf8e,"Apricot"},{0xffdec6,"Cream"},{0x92dc3b,"Lime"},{0x164e86,"Navy"},{0x4b2b74,"Plum"},{0xf990a6,"Blush"}
  };
  color_set = set_new(LB_COLOR, "Studio", "Essentials", 0); FR(i, LEN(start)) c_add(HX(start[i].c), start[i].name);
  FR(i, 8) FR(j, 10) {
    u32 c = j == 0 ? mix(HX(0x1a1727),HX(0xf5f6fa),i*35) : j == 1 ? mix(HX(0x3c2318),HX(0xffecc2),i*35) : mix(HX(start[j].c), i<4 ? HX(0x150f28) : ~0u, i<4 ? (4-i)*47 : (i-3)*50);
    c_add(c, u_f("%s %d",j == 0 ? "Grey" : j == 1 ? "Earth" : start[j].name,i+1));
  }
  static const struct { const char *group,*name,*hex; } pixel[]={
    {"Pixel","Sprites 64",
      "000000262741404365636f8b94a2b6c1cfdfe2edf3ffffff"
      "3c1c3557263b8e3748c84755ee6264ff9587fac6abffe4ce"
      "382139633240994638c66a36e6964affbd64ffd786ffefc2"
      "4234276b501e996b1cc68f18efb420ffde39fff478fffacd"
      "1333351853421a75512c995456be5693d960caf283eeffba"
      "0d2b41204d6019697920879835afb952d4ce86efe1ccfff3"
      "151d432129663439954655bf407de143aafa79d5ffbef3ff"
      "301b524c236d6c2f918842b5b359d3dc76e8f5a8f9fbd7ff"},
    {"Pixel","Fireflies 16","19162c2f2d4a535175827caac3b6d9f7edde365355658464a0be78dbeb8affe65eea9950c15c59f686908375d164cbe9"},
    {"Pixel","Arcade 16","110e2627224b5544a68969ff266fee0dc7ff10e3bb44ff89edff52ffad21f15632ff1d72f653c4ffd2c2bfedfbfffef5"},
    {"Pixel","Garden 16","1d182537203d7b344fa94547ee6058ef9961fbce75fffaaf16404c1a695f3e944e92c249d2e678acded767b6cb4580ad"},
    {"Pixel","Cocoa 8","24152b42203d7135469b4c48c66f4fe09d65eec790fff5d6"},
    {"Pixel","Moonlit 8","100e22241a423c2c68553f967757b59489d2b2bee6e8f8fc"},
    {"Pixel","Pocket 4","12373139714889ab4fe4e996"},
    {"Pixel","Ice 4","1716312855744daea1ccfbed"},
    {"Pixel","Mono 2","000000ffffff"},
    {"Pastels","Peach chiffon","5349649b7786e39491fda899ffc1a8ffddb1fff0cdfffbf4"},
    {"Pastels","Lemon meringue","6b5951b28266d99e6affc375ffde7dffe697fff5cafffff4"},
    {"Pastels","Mint sorbet","31605d62958c83b8ac95dfc0bdf5cce6fac8fbf9d5ffd8d9"},
    {"Pastels","Tea roses","53384d9a6370c47e90f09ba5ffb7b4ffd4c9f8e6dca6c5b9"},
    {"Pastels","Macarons","644862af8f98fbb0c2fccba8fff0a4c8efba98d8ecc7b8fb"},
    {"Pastels","Cloud candy","6556809396cca9b5e9adccf5b9e4f4e8e1fdfebfdaffdee6"},
    {"Pastels","Lavender milk","5045677e69a5a68ec5b69edac7b9f3dcd2fbf7e1f1fff2ee"},
    {"Pastels","Blush linen","704859aa827ac68e7bd69987e3b19df2d1b8f9e9d9fef8ee"},
    {"Illustration/Comics","Sunday strip","20182b2a3b763fa5d257bf71fed248f7753de43645fff0cd"},
    {"Illustration/Comics","City vigil","070b1e172044313a5a386098548cba76b9d9fbcd5be94b48"},
    {"Illustration/Comics","Manga screen","08090b252832464b546e7480979da9bcc3cde5ebeeffffff"},
    {"Illustration/Comics","Magical girl","3727567851adaf77dfff629effa5b5ffd67574e3e6fff3dc"},
    {"Illustration/Comics","Space serial","301644642680b72ea0eb385ef47239f6c4461d94b8d3fcfb"},
    {"Illustration/Comics","Spooky issue","22122c45386159509379a47e9dd25cc6f277f17c39ffc85a"},
    {"Illustration/Comics","Speed lines","261829652541ba202de83729ff7735febf43fff09ffff9ed"},
    {"Illustration/Comics","Sketchbook","2d272c61444399554eba7752cf9a6ae3bc91f7e3c72e719b"},
    {"Illustration/Portrait","Cool ivory","55343e875761a3676dc88483e7a59af9c3b0ffdccbfff2de"},
    {"Illustration/Portrait","Warm ivory","59343a8f4c45af6351ce7c5dee9b70f6bb8effdbb0fff1d5"},
    {"Illustration/Portrait","Golden beige","412536704034965532bb7241d98d4cecab6cf9c58effe1b9"},
    {"Illustration/Portrait","Olive beige","362835604237855843a97350bd925ed7ad72edc78dffddb4"},
    {"Illustration/Portrait","Rich rose","2d151f4a1f2a6d303193463ea85648c8735ce69a7af9c6a4"},
    {"Illustration/Portrait","Deep gold","1d131c371f224d2b2669392988502da66c39c28c51e5b474"},
    {"Illustration/Portrait","Cool umber","190f1b2a17233c222a562e32713e39895449a8725ec79478"},
    {"Illustration/Portrait","Deep umber","130f1a24141d321c2246262960352a784634965c47b87755"},
    {"Illustration/Hair","Ebony gloss","0d0c1618162431293b5d576e9991ae544f6d2c283d161522"},
    {"Illustration/Hair","Walnut curls","26182043242a5a333083462db8703eeeb07396552c4f3027"},
    {"Illustration/Hair","Copper bob","3818206c2a279c3b25cd592bf58340fbc774ffa54fa44124"},
    {"Illustration/Hair","Honey blonde","583431794930a56a34cf943eedb966ffd795fff2bcffc277"},
    {"Illustration/Hair","Silver braid","30243359475c77708ba5a9c3d8dfebf7f5fcd1d3e5817996"},
    {"Illustration/Hair","Electric dye","230f364920839636b9573ed8126deb16bbe943f5e2d2ffef"},
    {"Materials/Metals","Bright gold","391920a6511fe79528ffe366ffffc1d07d21904b1ae0992d"},
    {"Materials/Metals","Rose copper","421932864243d47956febd98fff3ddcd735b802f37e99379"},
    {"Materials/Metals","Brushed steel","131b2b3342596e8092ccd8e0fffdf2748399344154aabdc9"},
    {"Materials/Metals","Mirror chrome","0e1a353653809fd2faf7fbff49455231252fbba089f8e4c9"},
    {"Materials/Metals","Old bronze","211b19524129907447bda164f0d38676604038635e7ea980"},
    {"Materials/Metals","Black titanium","101119202630414959757b88b6c0c757606d242b3b111624"},
    {"Materials/Surfaces","Redwood","3817255b2d2c894734ac593dc47c52d39d75a05c40653226"},
    {"Materials/Surfaces","Pale oak","603e2b876040b28959c9a871e4c38bfadcafeec88fcda474"},
    {"Materials/Surfaces","Brickwork","512b3471353694473eb76147d3835ceca67c9e9582e1cfae"},
    {"Materials/Surfaces","Porcelain","35455b55668e7e9bbfbdcfe5e5f1f6fefceeeecacad095aa"},
    {"Materials/Surfaces","Obsidian","12111a1e192c34314b514e78867ca2433758272133100f16"},
    {"Materials/Surfaces","Turquoise glass","0b35430d677616a7ae4be3cdadfdf2f5fffc73cfd223758d"},
    {"Materials/Surfaces","Denim","161e351d2b4b25446c3257864f74a06b98bb97b6d5dfcdad"},
    {"Materials/Surfaces","Soft leather","361c21632f26854429a46033c88646eca46b9a5933593023"},
    {"Nature/Landscape","Pine forest","081f280e393c1853412971545494578bb557caec87ecfad8"},
    {"Nature/Landscape","Desert mesa","48253b7e3940b44c36d4663af69456ffc37bffdfaf579cba"},
    {"Nature/Landscape","Coral reef","04234c064478057c9a0cb9b1a1ebd1f3dd82ff805cdc3857"},
    {"Nature/Landscape","Alpine trail","18233b30516c6392a4a3d2e0edfaf3aabd75527e52285247"},
    {"Nature/Landscape","Rainy street","10142422334c394d67657a9297a7b0cfd7d8e9ad57c75b56"},
    {"Nature/Landscape","Golden harvest","442535773a2aa35125cb762ef0a336fbd85efff1a86d8539"},
    {"Nature/Landscape","Wetlands","192b37244a54367375638f87abc69cece4b9a583456c5938"},
    {"Nature/Landscape","Canyon dusk","3520396b35529c4561d9635dff935effc681725393312760"},
    {"Nature/Flowers","Wild poppies","2a302747633986a343ffd03cfe8038ec3435a415354a172a"},
    {"Nature/Flowers","Hydrangea","2e25525c48978275dca8a1f7d2c4fff3d8f59cc192437767"},
    {"Nature/Flowers","Orchid house","48124f861c70b835a1e36dd3ffb0e5fbdc7c619e5b315745"},
    {"Nature/Flowers","Cherry blossom","402e397b424fc06173ea8c9afab6bffddbe1fff7f48a9e64"},
    {"Nature/Flowers","Sunflowers","4b2528844224ba631be59212fbc621ffe57898a62f567032"},
    {"Nature/Flowers","Water lilies","16374b0a627423968785bd71bbdc99f5ede6fdacc3e56893"},
    {"Game art/Worlds","Frost cave","0d1634193367225b94298cba41becf74e1e3b2f9f8f5ffff"},
    {"Game art/Worlds","Lava keep","100f1b2c163054203a9b202be3391ffb8018ffcd3dfff699"},
    {"Game art/Worlds","Swamp ruins","161b202439383e5a486477509da549d1d65be8f993c46071"},
    {"Game art/Worlds","Sky kingdom","15234c2455924383cc6cbcea9ce7fff7ffffffd05ebc7837"},
    {"Game art/Worlds","Crystal cavern","160f383721787215c3ae44e8ea8cff40bbeb61ffedfefafa"},
    {"Game art/Worlds","Sand temple","392633603739965133c67d39e8aa52f4cd80ffe7aa299f9f"},
    {"Game art/Worlds","Bonus stage","1c144b5d2aaac536c9fb3788ff6844ede45c17d8c57af8ff"},
    {"Game art/Worlds","Dungeon torch","1717252a283b44445262617094959cd75825ffaa2bfde68f"},
    {"Game art/Retro","Pocket dusk","22192d41234f763563b04065de6267fa986bfdb98bffd9ad"},
    {"Game art/Retro","Amber CRT","120b0927160e442410703615ac511cdc7b17ffa72affe082"},
    {"Game art/Retro","Green CRT","07150f0929190b4025126538218f4b42bb5a86ef75ceffb4"},
    {"Game art/Retro","Night drive","160c323122746731aad738aef85577fea33f4ce9fa1b70e2"},
    {"Game art/Retro","Plastic toy","29213cc7382df27531ffcb2041b94e37bed12951cdf8f3df"},
    {"Game art/Retro","Floppy disk","141232352a665752969391c3caace6f4f7e649d1caec518c"},
    {"Game art/Retro","Terminal","19232a37474d89a29eaec8ba2fdba5eaa143e758656ac0e2"},
    {"Game art/Retro","Bubble arcade","111b513c40a1318aff23d5ef7bf9b5fcd239ff79a7f3c8ff"},
    {"Print","Process ink","19182000a1deec008cffe300006db600a651ed2939f7f6ee"},
    {"Print","Two ink poster","162f612853956189bab6d2e5f8efd6ffb07bf366407c342e"},
    {"Print","Risograph style","35174a044ecd00a17842dbb1ffea31ff8839ff4364f5efdb"},
    {"Print","Old newspaper","241c174536296e5c42938068aa987cccb994e4d5b6f4eccd"},
    {"Print","Linocut","16283627454859716a8f9b7bd4c8a5f8e7c8d16643923332"},
    {"Print","Blueprint","071b430a32721447992362b84384dd87b9f5bce6ffeffbff"},
    {"Print","Wax crayons","a6194af04f39e49626f5d4355ea437069b96225abe7846a2"},
    {"Print","Letterpress","37333564595ce9d8c7fcf3df856948b94d40204555426e72"},
    {"Specialty","Thermal camera","0906202612706e148fb7177df64149fd8c22fde047fffff0"},
    {"Specialty","Infrared garden","1c171f382d3f904257d86879f49d9cffc2b099e5ea158baf"},
    {"Specialty","Deep UV","180d243312625b16a38541cdc175fff133b3fc90d4ccebff"},
    {"Specialty","Patina","2a282351422f997652c18e6247665d45877479ae96b6d5c0"},
    {"Specialty","Night vision","13181623462c33774243a15179c3659de668b0f782e8ffd2"},
    {"Specialty","Iridescent","50185f723d9b9869ed72baf58deed0f4ed87f9adc0db70c9"},
    {"Specialty","Earth map","0f30603d7cb481c0d049894b9caf5cd3b966947453fcfcf8"},
    {"Specialty","X ray","0a1118122a39275266437b9186b5cbafcfdbd7edf1f7fdfb"},
  };
  c_sprite=L.ns,c_special=L.ns+9,c_last=L.ns+LEN(pixel);
  FR(i,LEN(pixel)) {
    set_new(LB_COLOR,pixel[i].group,pixel[i].name,0);
    for (const char *p=pixel[i].hex; *p; p+=6) {
      char hex[7]; memcpy(hex,p,6),hex[6]=0;
      int j=(int)(p-pixel[i].hex)/6;
      static const char *const ramp[]={"Grey","Rose","Orange","Gold","Green","Turquoise","Blue","Violet"};
      c_add(HX(strtoul(hex,0,16)),u_f("%s %d",i?pixel[i].name:ramp[j/8],(i?j:j%8)+1));
    }
  }
  static const struct { const char *name; u32 c[4]; } skin[] = {
    {"Rose",{0x2e1522,0x874240,0xe6927e,0xffe2d2}}, {"Warm",{0x301628,0x964e3a,0xdb8660,0xffdcb7}}, {"Gold",{0x2a1617,0x7f452b,0xce8650,0xffe1a9}},
    {"Olive",{0x241417,0x74412d,0xbb7a49,0xf1c89b}}, {"Amber",{0x29141b,0x663122,0xaf5029,0xe8a867}}, {"Chestnut",{0x1b111c,0x582c24,0x975033,0xd5936b}},
    {"Umber",{0x170f17,0x421d1c,0x79402a,0xc77d54}}, {"Mahogany",{0x160b16,0x381723,0x662e31,0xb76754}}, {"Coffee",{0x140d16,0x2b1b20,0x533025,0x9a6250}},
    {"Ebony",{0x100814,0x231720,0x3a2630,0x804d40}}
  };
  set_new(LB_COLOR, "Studio", "Portrait", 0);
  FR(j, LEN(skin)) FR(i, 10) c_add(c_at(skin[j].c, 4, i, 9), u_f("%s %02d", skin[j].name, i+1));
  set_new(LB_COLOR, "Studio", "Greys", 0);
  FR(j, 5) FR(i, 20) { static const u32 ends[][2] = {{0x000000,0xffffff},{0x150f10,0xfff6eb},{0x0e0e1a,0xf3faff},{0x0b1815,0xf6fff5},{0x170b15,0xfff6f9}};
    static const char *const name[] = {"Neutral","Warm","Cool","Green","Mauve"}; c_add(c_at(ends[j], 2, i, 19), u_f("%s grey %02d", name[j], i+1)); }
  FR(j, LEN(c_theme)) {
    if (!(j % 4)) { static const char *const sets[] = {"Citrus","Greens & blues","Blue to pink","Minerals","Metals","Seasons","Sky light","Pop"}; set_new(LB_COLOR, "Collections", sets[j / 4], 0); }
    static const u8 at[]={0,16,32,48,64,85,107,128,149,171,192,208,224,240,255};
    const u32 *c=c_theme[j].c;
    Paint p={P_LINEAR,{HX(c[0]),HX(c[4])},ID,3,{64,128,192},{HX(c[1]),HX(c[2]),HX(c[3])}};
    FR(i,LEN(at)) c_add(paint_at(&p,ID,at[i]/255.f,0),u_f("%s %02d",c_theme[j].name,i+1));
  }
  static const char *const hue[] = {"Red","Vermilion","Orange","Amber","Yellow","Citron","Lime","Leaf","Green","Jade","Emerald","Teal","Cyan","Sky","Azure","Cobalt","Blue","Iris","Violet","Purple","Magenta","Fuchsia","Rose","Crimson"};
  static const char *const mode[] = {"Bright","Vivid","Pastel","Muted","Earth","Deep"};
  FR(j, LEN(mode)) {
    set_new(LB_COLOR, "Spectrum", mode[j], 0);
    FR(i, LEN(hue)) FR(k, 12) {
      float p = k / 11.f, s = (float[]){1,.9f,.52f,.42f,.67f,.79f}[j] * (1 - p * p * .77f), v = (float[]){.6f,.28f,.84f,.45f,.31f,.12f}[j] + p * (float[]){.4f,.68f,.16f,.43f,.42f,.46f}[j];
      c_add(u_hsv(i / 24.f, s, v), u_f("%s %s %02d", mode[j], hue[i], k+1));
    }
  }
  c_firststudy=L.ns,c_studies(),c_end=L.ns;
}
static int l_register(int, const char *, Buf *);
static __attribute__((noinline)) void c_copy(char *s, int cap, const char *p, int n) {
  if (cap<1) return;
  int i = CL(n,0,cap-1); while (i && i<n && (p[i]&192)==128) i--;
  FR(j,i) s[j] = (u8)p[j] < 32 ? ' ' : p[j];
  while (i && s[i-1]==' ') i--;
  s[i]=0;
}
static int c_line(Rd *r, char *s, int cap) {
  int j = r->i; if (j>=r->n) return *s=0;
  while (r->i < r->n && r->p[r->i]!='\n' && r->p[r->i]!='\r') r->i++;
  c_copy(s,cap,(const char *)r->p+j,r->i-j);
  if (r->i < r->n && r->p[r->i++]=='\r' && r->i<r->n && r->p[r->i]=='\n') r->i++;
  return 1;
}
static u8 *c_zipentry(const u8 *e,Rd raw,int m,int *size,int limit) {
  u32 z; memcpy(&z,e+24,4);
  if (z>(u32)limit || (!m && raw.n>limit)) return io_limit(),NULL;
  return z_extract(e,raw,m,size);
}
static u8 *c_zip(const u8 *d, int n, const char *file, int *size, int limit) {
  if (size) *size=0;
  if (!d || n<22 || !io_ok()) return 0;
  Rd dir = z_dir(d,n), raw; char s[256]; int m; const u8 *e;
  while ((e=z_entry(&dir,n,s,&raw,&m))) if (!strcmp(s,file)) return c_zipentry(e,raw,m,size,limit);
  return 0;
}
static float c_num(double x) { return x>=-1e7 && x<=1e7 ? (float)x : 0; }
static float c_float(u32 v) { float x; memcpy(&x,&v,4); return c_num(x); }
static const char *c_key(const char *s, const char *name) {
  int n = strlen(name);
  for (const char *p=s; (p=strstr(p,name)); p+=n) if ((p==s || p[-1]=='"') && p[n]=='"') {
    p+=n+1, p+=strspn(p," \t\r\n"); if (*p!=':') return 0; p++; return p+strspn(p," \t\r\n");
  }
  return 0;
}
static float c_val(const char *s, const char *name, float def) {
  const char *p = c_key(s,name); return p ? c_num(strtod(p,0)) : def;
}
static void c_utf16(Rd *r, u32 n, char *s, int cap) {
  int j = 0;
  if ((u32)r->i>(u32)r->n || n>(u32)(r->n-r->i)/2) r->err=1,n=0;
  for (; n; n--) {
    int c = rd16b(r);
    if (c>=0xd800 && c<=0xdbff && n>1) { int lo = rd16b(r); n--, c = lo>=0xdc00 && lo<0xe000 ? 65536 + (c-0xd800)*1024 + lo-0xdc00 : 0xfffd; }
    else if (c>=0xd800 && c<0xe000) c=0xfffd;
    int m = c<128 ? 1 : c<2048 ? 2 : c<65536 ? 3 : 4;
    if (!c || j+m>=cap) { rdn(r,(n-1)*2); break; }
    s[j++] = m==1 ? MAX(c,32) : (0xff << (8-m)) | (c >> (6*m-6));
    while (--m) s[j++] = 0x80 | (c >> (6*m-6) & 63);
  }
  s[j] = 0;
}
static int c_u16(Buf *b, const char *s) {
  int n = 1;
  while (*s) {
    u32 c=(u8)*s++; int m = c<128 ? 0 : c<224 ? 1 : c<240 ? 2 : 3;
    if (m) c &= 63>>m;
    while (m && (*s&192)==128) c = (c<<6) | (*s++&63), m--;
    if (m || c>0x10ffff || (c>=0xd800 && c<=0xdfff)) c=0xfffd;
    if (c>=65536) { c-=65536; if (b) put16b(b,0xd800+(c>>10)); n++, c=0xdc00+(c&1023); }
    if (b) put16b(b,c);
    n++;
  }
  if (b) put16b(b,0);
  return n;
}
static float c_unit(float x) { return x>0?MIN(1,x):0; }
static int c_byte(float x) { return (int)(c_unit(x)*255+.5f); }
static u32 c_rgb(float x, float y, float z) { return RGBA(c_byte(x),c_byte(y),c_byte(z),255); }
static float c_xyz(float x) { return x>.206897f ? x*x*x : (x-16.f/116)/7.787f; }
static float c_srgb(float x) { return x<=.0031308f ? 12.92f*x : 1.055f*powf(x,1.f/2.4f)-.055f; }
static u32 c_model(int m, float a, float b, float c, float d) {
  if (m==7) {
    float l=(a+16)/116, x=.96422f*c_xyz(l+b/500), y=c_xyz(l), z=.82521f*c_xyz(l-c/200);
    return c_rgb(c_srgb(3.13386f*x-1.61687f*y-.49061f*z),c_srgb(-.97877f*x+1.91614f*y+.03345f*z),c_srgb(.07195f*x-.22899f*y+1.40524f*z));
  }
  return m==0 ? c_rgb(a,b,c) : m==1 ? u_hsv(c_unit(a),c_unit(b),c_unit(c)) : m==2 ? c_rgb((1-a)*(1-d),(1-b)*(1-d),(1-c)*(1-d)) : m==8 ? c_rgb(a,a,a) : 0;
}
static void c_push(Buf *b, u32 c, const char *s) {
  Color t = {c}; if (s) c_copy(t.name,sizeof t.name,s,strlen(s));
  if (b->n>=65535*(int)sizeof t) b->cap=-1,io_limit(); else put(b,&t,sizeof t);
}
static int c_adobe(const char *name, const u8 *d, int n) {
  Buf b={0}; Rd r={d,n}; char s[28];
  if (n>=12 && !memcmp(d,"ASEF",4)) {
    r.i=8; u32 count=rd32b(&r); if (count>(u32)n/6) return 0;
    for (int i=0;i<(int)count && b.cap>=0 && io_ok();i++) {
      int type=rd16b(&r), size=rd32b(&r); const u8 *p=rdn(&r,size); if (!p) break;
      if (type!=1) continue;
      Rd a={p,size}; int len=rd16b(&a); c_utf16(&a,len,s,28);
      p=rdn(&a,4); if (!p) continue;
      int m=!memcmp(p,"RGB",3)?0:!memcmp(p,"CMYK",4)?2:!memcmp(p,"LAB",3)?7:((*p|32)=='g'?8:-1);
      float x[4]={0}; FR(j,m==8?1:m==2?4:3) x[j]=c_float(rd32b(&a));
      if (!a.err && m>=0) c_push(&b,c_model(m,m==7?x[0]*100:x[0],x[1],x[2],x[3]),s);
    }
  } else if (i_ext("aco",name)) {
    FR(pass,2) {
      int v=rd16b(&r), count=rd16b(&r); if ((v!=1 && v!=2) || count>(r.n-r.i)/10) { r.err=1; break; }
      if (!pass && v==1 && n>=8+count*10 && d[5+10*count]==2) { r.i+=count*10; continue; }
      FR(i,count) {
        int m=rd16b(&r), a=rd16b(&r), y=rd16b(&r), z=rd16b(&r), t=rd16b(&r); *s=0;
        if (v==2) { u32 len=rd32b(&r); c_utf16(&r,len,s,28); }
        if (r.err) break;
        u32 c = m==7 ? c_model(7,a*.01f,(int16_t)y*.01f,(int16_t)z*.01f,0) : m==8 ? c_model(8,1-a*.0001f,0,0,0) :
          m==9 ? c_model(2,a*.0001f,y*.0001f,z*.0001f,t*.0001f) : m==2 ? c_model(2,1-a/65535.f,1-y/65535.f,1-z/65535.f,1-t/65535.f) :
          c_model(m,a/65535.f,y/65535.f,z/65535.f,t/65535.f);
        if (c) c_push(&b,c,s);
      }
      break;
    }
  } else if ((n==768 || n==772) && i_ext("act",name)) {
    int count=n==772 ? (d[768]<<8)+d[769] : 256, a=n==772 ? (d[770]<<8)+d[771] : -1;
    if (count>256) return 0;
    FR(i,count ? count : 256) c_push(&b,RGBA(d[i*3],d[i*3+1],d[i*3+2],i==a?0:255),0);
  }
  return r.err ? (free(b.p),0) : l_register(LB_COLOR,name,&b);
}
static int c_ase(Buf *b) {
  Set t=L.set[lib_set(LB_COLOR)]; put(b,"ASEF",4), put16b(b,1), put16b(b,0), put32b(b,t.n);
  FR(i,t.n) {
    Color x=L.color[t.first+i]; int size=c_u16(0,x.name);
    put16b(b,1), put32b(b,20+2*size), put16b(b,size), c_u16(b,x.name), put(b,"RGB ",4);
    FR(j,3) { float y=CH(x.c,j)/255.f; u32 a; memcpy(&a,&y,4), put32b(b,a); }
    put16b(b,2);
  }
  return t.n && b->cap>=0;
}
static int c_aco(Buf *b) {
  Set t=L.set[lib_set(LB_COLOR)]; if (t.n>65535) return 0;
  FR(v,2) {
    put16b(b,v+1), put16b(b,t.n);
    FR(i,t.n) {
      Color x=L.color[t.first+i]; put16b(b,0); FR(j,3) put16b(b,CH(x.c,j)*257); put16b(b,0);
      if (v) put32b(b,c_u16(0,x.name)), c_u16(b,x.name);
    }
  }
  return t.n && b->cap>=0;
}
static int c_act(Buf *b) {
  Set t=L.set[lib_set(LB_COLOR)]; int a=-1;
  FR(i,256) { u32 c=i<t.n?L.color[t.first+i].c:0; put(b,&c,3); if (i<t.n && (c>>24)<128 && a<0) a=i; }
  return put16b(b,MIN(256,t.n)), put16b(b,a), t.n && b->cap>=0;
}
static void c_hex(Buf *b, const char *s, int argb, const char *name) {
  s+=*s=='#'; int k=strspn(s,"0123456789AaBbCcDdEeFf");
  if ((k!=6 && k!=8 && k!=3) || (s[k] && !strchr(" ,;}",s[k]))) return;
  u32 q=strtoul(s,0,16), a=k==8?(argb?q>>24:q&255):255;
  if (k==8 && !argb) q>>=8;
  if (k==3) q=((q&3840)<<8|(q&240)<<4|(q&15))*17;
  c_push(b,(HX(q)&0xffffff)|(a<<24),name);
}
static int c_pal(const char *name, const u8 *d, int n) {
  Buf b={0}; Rd r={d,n}; char s[512];
  if (n<3 || n>(16<<20)) return 0;
  if (n>=24 && !memcmp(d,"RIFF",4) && !memcmp(d+8,"PAL data",8)) {
    r.i=22; int z=rd16(&r); if (z>(n-24)/4) z=__builtin_bswap16(z);
    if (z>(n-24)/4) return 0;
    FR(i,z) c_push(&b,rd32(&r)|0xff000000,0);
  } else if (n>=22 && !memcmp(d,"SLCC\0\1",6)) {
    r.i=6; u32 k=rd32(&r); if (k>(u32)n || !rdn(&r,k) || rd32(&r)!=4) return 0;
    u32 z=rd32(&r); rd32(&r); if (z>65535) return io_limit();
    FR(i,(int)z) { int m=rd32(&r); const u8 *p=rdn(&r,m); if (m<4 || !p) return free(b.p),0; c_push(&b,RGBA(p[0],p[1],p[2],p[3]),0); }
  } else if (i_ext("gpl pal hex txt soc css",name)) {
    int off=!memcmp(d,"\xef\xbb\xbf",3)?3:0; r.i=off;
    int rgb=(n>=off+12 && !memcmp(d+off,"GIMP Palette",12)) || (n>=off+8 && !memcmp(d+off,"JASC-PAL",8));
    int pdn=i_ext("txt",name), soc=i_ext("soc",name), css=i_ext("css",name);
    if (!rgb && i_ext("gpl pal",name)) return 0;
    while (b.cap>=0 && io_ok() && c_line(&r,s,sizeof s)) {
      char *p=s+strspn(s," "), *end; if (!*p || *p==';') continue;
      if (rgb) {
        int x[3], ok=1;
        FR(j,3) { long a=strtol(p,&end,10); if (p==end || a<0 || a>255) { ok=0; break; } x[j]=a, p=end; }
        if (ok) c_push(&b,RGBA(x[0],x[1],x[2],255),p+strspn(p," "));
      } else if (soc) {
        char x[16], nm[28]={0}; if (!strncmp(p,"<draw:color ",12) && xml_attr(p,"draw:color",x,16)) xml_attr(p,"draw:name",nm,28), c_hex(&b,x,0,nm);
      } else if (css) { while ((p=strchr(p,'#'))) c_hex(&b,p++,0,0); }
      else c_hex(&b,p,pdn,0);
    }
  }
  return l_register(LB_COLOR,name,&b);
}
static int c_columns(int n) {
  return n<=8?MAX(1,n):n==42?7:n==60 || n==15?15:n==288?12:n==100?10:n>128 && !(n%16)?16:!(n%8)?8:!(n%12)?12:10;
}
static int c_fit(int row,int cap) {
  if (row<=cap || (row==7 && cap>=6)) return row;
  for (int m=row/2;m>=2;m--) if (m<=cap && !(row%m)) return m;
  return MAX(1,cap);
}
static int c_text(Buf *b, int k) {
  Set t=L.set[lib_set(LB_COLOR)];
  if (!k) putfmt(b,"GIMP Palette\nName: %s\nColumns: %d\n#\n",t.name,c_columns(t.n));
  if (k==1) putfmt(b,"JASC-PAL\r\n0100\r\n%d\r\n",t.n);
  if (k==3) putfmt(b,";paint.net Palette File\r\n");
  if (k==4) putfmt(b,":root {\n");
  FR(i,t.n) {
    Color x=L.color[t.first+i]; int r=CH(x.c,0),g=CH(x.c,1),z=CH(x.c,2),a=x.c>>24;
    if (!k) putfmt(b,"%3d %3d %3d\t%s\n",r,g,z,x.name);
    if (k==1) putfmt(b,"%d %d %d\r\n",r,g,z);
    if (k==2) putfmt(b,"%02X%02X%02X\n",r,g,z);
    if (k==3) putfmt(b,"%02X%02X%02X%02X\r\n",a,r,g,z);
    if (k==4) putfmt(b,"  --paint-%d: #%02x%02x%02x%02x;\n",i+1,r,g,z,a);
  }
  if (k==4) putfmt(b,"}\n");
  return t.n && b->cap>=0;
}
static int c_gpl(Buf *b) { return c_text(b,0); }
static int c_jasc(Buf *b) { return c_text(b,1); }
static int c_hexout(Buf *b) { return c_text(b,2); }
static int c_pdn(Buf *b) { return c_text(b,3); }
static int c_css(Buf *b) { return c_text(b,4); }
static float c_attr(const char *s, const char *attr, float def) { char t[48]; return xml_attr(s,attr,t,sizeof t)?c_num(strtod(t,0)):def; }
static int c_books(const char *name, const u8 *d, int n) {
  int k=i_ext("swatches",name)?0:i_ext("kpl",name)?1:i_ext("sbz",name)?2:-1;
  if (k<0) return 0;
  char *txt=(char *)c_zip(d,n,!k?"Swatches.json":k==1?"colorset.xml":"swatchbook.xml",0,16<<20);
  if (!txt) return 0;
  Buf b={0}; char *p=txt, *e, title[28]={0};
  if (!k) {
    while (b.cap>=0 && io_ok() && (p=strchr(p,'{')) && (e=strpbrk(++p,"{}"))) {
      if (*e=='{') { p=e; continue; }
      *e=0;
      float v=c_val(p,"brightness",-1);
      if (v>=0) {
        u32 h=c_model(1,c_val(p,"hue",0),c_val(p,"saturation",0),v,0);
        c_push(&b,(h&0xffffff)|((u32)c_byte(c_val(p,"alpha",1))<<24),0);
      }
      p=e+1;
    }
  } else while (b.cap>=0 && io_ok() && (p=strchr(p,'<'))) {
    if (!strncmp(p,"<ColorSetEntry ",15)) *title=0, xml_attr(p,"name",title,28);
    if (!strncmp(p,"<color>",7)) *title=0;
    if (!strncmp(p,"<dc:title>",10) || (!*title && !strncmp(p,"<dc:identifier>",15))) {
      char tag[180]; const char *v=p+(p[4]=='t'?10:15);
      snprintf(tag,sizeof tag,"<x t=\"%.*s\">",MIN(170,(int)strcspn(v,"<")),v),xml_attr(tag,"t",title,28);
    }
    float x[4]={0}; int m=-1;
    if (!strncmp(p,"<values ",8)) {
      char a[24]; if (xml_attr(p,"model",a,24) && (e=strchr(p,'>'))) {
        m=!strcmp(a,"RGB")?0:!strcmp(a,"CMYK")?2:!strcmp(a,"Lab") || !strcmp(a,"LAB")?7:!strcmp(a,"GRAY")?8:-1;
        e++; FR(i,4) x[i]=c_num(strtod(e,&e));
      }
    } else {
      const char *letters=0;
      if (!strncmp(p,"<RGB ",5) || !strncmp(p,"<sRGB ",6)) m=0,letters="rgb";
      if (!strncmp(p,"<CMYK ",6)) m=2,letters="cmyk";
      if (!strncmp(p,"<Lab ",5)) m=7,letters="Lab";
      if (letters) for (int i=0; letters[i]; i++) x[i]=c_attr(p,(char[]){letters[i],0},0);
      if (m==0 && MAX(x[0],MAX(x[1],x[2]))>1) FR(i,3) x[i]/=255;
    }
    if (m>=0) c_push(&b,c_model(m,x[0],x[1],x[2],x[3]),title), *title=0;
    p++;
  }
  return free(txt),l_register(LB_COLOR,name,&b);
}
static int c_swatches(Buf *b) {
  Set t=L.set[lib_set(LB_COLOR)]; Zip z={0}; Buf x={0};
  putfmt(&x,"[{\"name\":\"");
  for (const char *s=t.name;*s;s++) { if (*s=='"' || *s=='\\') put8(&x,'\\'); put8(&x,*s); }
  putfmt(&x,"\",\"swatches\":[");
  FR(i,t.n) {
    u32 c=L.color[t.first+i].c; int r=CH(c,0), g=CH(c,1), a=CH(c,2), v=MAX(r,MAX(g,a)), d=v-MIN(r,MIN(g,a));
    float h=!d?0:v==r?(g-a)/(float)d:v==g?2+(a-r)/(float)d:4+(r-g)/(float)d;
    putfmt(&x,"%s{\"hue\":%.8g,\"saturation\":%.8g,\"brightness\":%.8g,\"alpha\":%.8g}",i?",":"",(h+6*(h<0))/6,v?d/(float)v:0,v/255.f,(c>>24)/255.f);
  }
  putfmt(&x,"]}]");
  if (x.cap<0) return free(x.p),0;
  return zip_add(&z,"Swatches.json",x.p,x.n,0),free(x.p),zip_end(&z),*b=z.b,t.n && b->cap>=0;
}
static int c_ggr(const char *name, const u8 *d, int n) {
  if (n<18 || memcmp(d,"GIMP Gradient",13)) return 0;
  Rd r={d,n}; char s[512]; Grad g={{P_LINEAR,{0,0},ID}};
  c_line(&r,s,512), c_line(&r,s,512);
  if (!strncmp(s,"Name: ",6)) c_copy(g.name,28,s+6,strlen(s+6)), c_line(&r,s,512);
  if (!*g.name) i_stem(g.name,28,name);
  long z=strtol(s,0,10); if (z<1 || z>65536) return z<1?0:io_limit();
  FR(i,z) {
    if (!c_line(&r,s,512)) return 0;
    char *p=s,*end; int x[11];
    FR(j,11) { x[j]=c_byte(c_num(strtod(p,&end))); if (p==end) return 0; p=end; }
    u32 a=RGBA(x[3],x[4],x[5],x[6]);
    if (!i) g.p.c[0]=a;
    else if (g.p.n<PX && (i*(PX+1))/z!=((i-1)*(PX+1))/z && x[0] && x[0]<255 && (!g.p.n || x[0]>g.p.at[g.p.n-1]))
      g.p.at[g.p.n]=x[0], g.p.cx[g.p.n++]=a;
    g.p.c[1]=RGBA(x[7],x[8],x[9],x[10]);
  }
  Buf b={0}; return put(&b,&g,sizeof g),l_register(LB_GRAD,name,&b);
}
static void j_escape(Buf *,const char *);
static int c_xml(Buf *b,int k) {
  Set s=L.set[lib_set(LB_COLOR)]; int n=s.n,cols=c_columns(n);
  if (!n) return 0;
  Buf x={0}; Zip z={0};
  putfmt(&x,"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
  if (!k) putfmt(&x,"<office:color-table xmlns:office=\"http://openoffice.org/2000/office\" xmlns:draw=\"http://openoffice.org/2000/drawing\">\n");
  if (k==1) {
    putfmt(&x,"<ColorSet version=\"2.0\" rows=\"%d\" columns=\"%d\" name=\"", (n+cols-1)/cols,cols),j_escape(&x,s.name),putfmt(&x,"\">\n");
    zip_add(&z,"mimetype","krita/x-colorset",16,1);
  }
  if (k==2) {
    putfmt(&x,"<SwatchBook version=\"0.7\" xmlns:dc=\"http://purl.org/dc/elements/1.1/\"><metadata><dc:format>application/swatchbook</dc:format><dc:title>");
    j_escape(&x,s.name),putfmt(&x,"</dc:title></metadata><materials>\n");
  }
  FR(i,n) {
    Color *v=L.color+s.first+i; int r=CH(v->c,0),g=CH(v->c,1),a=CH(v->c,2);
    putfmt(&x,"%s",!k?"<draw:color draw:name=\"":k==1?"<ColorSetEntry name=\"":"<color><metadata><dc:title>");
    if (*v->name) j_escape(&x,v->name); else putfmt(&x,"#%02X%02X%02X",r,g,a);
    if (!k) putfmt(&x,"\" draw:color=\"#%02x%02x%02x\"/>\n",r,g,a);
    if (k==1) putfmt(&x,"\" id=\"%d\" bitdepth=\"U8\" spot=\"false\"><sRGB r=\"%.8g\" g=\"%.8g\" b=\"%.8g\"/><Position row=\"%d\" column=\"%d\"/></ColorSetEntry>\n",i,r/255.,g/255.,a/255.,i/cols,i%cols);
    if (k==2) putfmt(&x,"</dc:title><dc:identifier>C%d</dc:identifier></metadata><values model=\"RGB\">%.8g %.8g %.8g</values></color>\n",i,r/255.,g/255.,a/255.);
  }
  if (!k) return putfmt(&x,"</office:color-table>\n"),*b=x,b->cap>=0;
  if (k==1) putfmt(&x,"</ColorSet>\n");
  if (k==2) {
    putfmt(&x,"</materials><book columns=\"%d\">\n",cols);
    FR(i,n) putfmt(&x,"<swatch material=\"C%d\"/>\n",i);
    putfmt(&x,"</book></SwatchBook>\n");
  }
  if (x.cap<0) return free(x.p),free(z.b.p),free(z.dir.p),0;
  zip_add(&z,k==1?"colorset.xml":"swatchbook.xml",x.p,x.n,0),free(x.p);
  if (k==1) zip_add(&z,"profiles.xml","<Profiles/>\n",12,0);
  return zip_end(&z),*b=z.b,b->cap>=0;
}
static int c_soc(Buf *b) { return c_xml(b,0); }
static int c_kpl(Buf *b) { return c_xml(b,1); }
static int c_sbz(Buf *b) { return c_xml(b,2); }
static int c_cls(Buf *b) {
  Set s=L.set[lib_set(LB_COLOR)]; Buf q={0}; int m=c_u16(&q,s.name)-1,n=(int)strlen(s.name);
  if (q.cap<0) return free(q.p),0;
  put(b,"SLCC\0\1",6),put32(b,8+m+n),put16(b,m);
  FR(i,m) put8(b,q.p[2*i] || q.p[2*i+1]>=128?'?':q.p[2*i+1]);
  free(q.p),put32(b,0),put16(b,n),put(b,s.name,n),put32(b,4),put32(b,s.n),put32(b,s.n*12);
  FR(i,s.n) put32(b,8),put32(b,L.color[s.first+i].c),put32(b,0);
  return s.n>0 && b->cap>=0;
}
static int c_gradient(Buf *b) {
  Paint p=*u_paint();
  if (p.kind<P_LINEAR) p=(Paint){P_LINEAR,{A.col[0],A.col[1]},ID};
  const char *name="Gradient";
  FR(i,L.n[LB_GRAD]) {
    Paint g=L.grad[i].p; g.g=p.g;
    if (!memcmp(&p,&g,sizeof p)) { name=L.grad[i].name; break; }
  }
  putfmt(b,"GIMP Gradient\nName: %.*s\n%d\n",(int)strcspn(name,"\r\n"),name,p.n+1);
  FR(i,p.n+1) {
    double x=i?p.at[i-1]/255.:0,y=i<p.n?p.at[i]/255.:1;
    putfmt(b,"%.10g %.10g %.10g",x,(x+y)*.5,y);
    FR(j,2) { u32 v=*u_stop(&p,i+j); FR(k,4) putfmt(b," %.8g",CH(v,k)/255.); }
    putfmt(b," 0 0 0 0\n");
  }
  return b->cap>=0;
}
#define C_FMT(ext,desc,load,save) {ext,desc,FM_OPEN|FM_SAVE|FM_PALETTE,load,save}
static const Fmt color_fmts[]={
  C_FMT("gpl","GIMP palette",c_pal,c_gpl), C_FMT("pal","JASC palette / RIFF",c_pal,c_jasc),
  C_FMT("ase","Adobe Swatch Exchange",c_adobe,c_ase), C_FMT("aco","Adobe swatches",c_adobe,c_aco),
  C_FMT("act","Adobe colour table (256)",c_adobe,c_act), C_FMT("swatches","Procreate palette",c_books,c_swatches),
  C_FMT("hex","Hex palette",c_pal,c_hexout), C_FMT("txt","Paint.NET palette",c_pal,c_pdn), C_FMT("css","CSS colours",c_pal,c_css),
  C_FMT("kpl","Krita palette",c_books,c_kpl), C_FMT("sbz","SwatchBook",c_books,c_sbz),
  C_FMT("soc","LibreOffice colours",c_pal,c_soc), C_FMT("cls","Clip Studio colours",c_pal,c_cls),
  C_FMT("ggr","GIMP gradient",c_ggr,c_gradient),{0}
};
#undef C_FMT
