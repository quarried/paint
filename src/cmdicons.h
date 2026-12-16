#define INK_aero 0xe1f3ff,0x335778,0x3a92e6
#define INK_water 0x6ec3f6,0x215985,0x116bbe
#define INK_mint 0x9ce7dc,0x226474,0x31b6a8
#define INK_navy 0x427eb9,0x193c64,0xacd8f6
#define INK_good 0xd7efff,0x264a6a,0x419106
#define INK_stop 0xd7e6f3,0x355372,0xc33118
#define INK_blue 0xd9ecfc,0x2a557c,0x2167b5
#define INK_ink 0x344b66,0x1a314d,0xf7fbff
#define INK_slate 0x6d859f,0x334961,0xdde8f3
#define INK_leaf 0x7bcc56,0x326224,0xf2f9e3
#define INK_gold 0xffbf3e,0x825223,0x237acc
#define INK_violet 0xc2a3ef,0x4d458a,0x885fc5
#define INK_steel 0xccdfed,0x384b62,0xeb8d24
#define INK_fire 0xffe172,0x9a5624,0xf1841d
#define INK_photo 0xfdf6da,0x6e502e,0xab7242
#define INK_vivid 0xffb041,0xa3384d,0x2b78d0
#define INK_cyan 0x6dd2ea,0x245b80,0xd34163
#define INK_mono 0x222d44,0x142138,0x82a2bd
#include "filtericons.h"
#define U_ART(X) \
  X(DOCKL,INK_aero,"*BnOnOcBcBn BkOk :CmNm +BkFkFcBcBk") \
  X(DOCKR,INK_aero,"*BnOnOcBcBn BkOk :CmNm +KkOkOcKcKk") \
  X(DOCKB,INK_aero,"*BnOnOcBcBn BkOk :CmNm +BfOfOcBcBf") \
  X(PANELS,INK_aero,"*BnOnOcBcBn BkOk :CmNm +BkEkEcBcBk +KkOkOcKcKk KgOg") \
  X(TABS,INK_aero,"*BmOmOdBdBm +BmGmGjBjBm HjOj KmKj :CiNi") \
  X(FLOAT,INK_aero,"FlBlBcLcLf *FoOoOgFgFo +FoOoOlFlFo :GjNj") \
  X(FOLD,INK_aero,"*BnOnOjBjBn BmDm !EdIhMdEd") \
  X(RESET,INK_water,"Cj^EoJn)Oh(Ib)Cf +BnBiGiBn IlIhLg") \
  X(SAVEAS,INK_navy,ICO_DISK " 0EWFPRDWIKU 8HQRGTIJS 3HRJSGT") \
  X(MERGED,INK_water,"BgBnJnJl *EkNkNcEcEk FgNg !HeLe :FjMj") \
  X(INVERT,INK_navy,"BlBoEo LoOoOl BeBbEb LbObOe HoIo HbIb BiBh OiOh *ElLlLeEeEl :ElLlEeEl") \
  X(GROW,INK_blue,"*FkKkKfFfFk BlBoEo BoFk KfOb LbObOe BeBbEb BbFf KkOo LoOoOl") \
  X(SHRINK,INK_blue,"*FkKkKfFfFk EoElBl BoEl LeOb OeLeLb EbEeBe EeBb LlOo OlLlLo") \
  X(SELLAY,INK_water,"BlBoEo LoOoOl BeBbEb LbObOe HoIo HbIb BiBh OiOh *DgGkJhLjMfEfDg !KlKl") \
  X(CFLIPH,INK_water,"*BdFmFdBd HoHb +JmOdJdJm") \
  X(CFLIPV,INK_water,"*DoMkDkDo BiOi +DgMgDbDg") \
  X(CROTR,INK_aero,"*BjIjIbBbBj :CiHi 068^B1I2^S3SEWEQMKEOE^O6H6^C59A") \
  X(CROTL,INK_aero,"*HjOjObHbHj :IiNi 0Q8^L1E2^434E0E6MCE8E^86F6^K5NA") \
  X(LCLIP,INK_navy,"*BeMeMbBbBe +HnOnOiHiHn CnCgFg BiCgEi") \
  X(LFLAT,INK_navy,"*BlHoOlHiBl BiHfOi +BdOdObBbBd") \
  X(LRAST,INK_blue,"CdBdBnMnMl !DgFkJgDg *IjKjKhIhIj +MjOjOhMhMj +IeKeKcIcIe *MeOeOcMcMe") \
  X(MEDIT,INK_navy,"HcBcBnOnOj *Gl)Ji(Gf)Di(Gl :FjGj +GbHeNkPiJcGb") \
  X(MSEL,INK_navy,"BlBoEo LoOoOl BeBbEb LbObOe HoIo HbIb BiBh OiOh *Hl)Ki(Hf)Ei(Hl :GjGi") \
  X(MINVERT,INK_ink,"*BnOnOcBcBn !Hm)Li(He)Di(Hm HmHe #Hm)Li(HeHm") \
  X(MTOGGLE,INK_stop,"*BnOnOcBcBn *Hm)Li(He)Di(Hm !CcNn !DcOn") \
  X(MAPPLY,INK_good,"HcBcBnOnOj *Gl)Ji(Gf)Di(Gl :FjGj !HeKbPi !HfKcPj") \
  X(MDROP,INK_stop,"HcBcBnOnOj *Gl)Ji(Gf)Di(Gl :FjGj !JgOb !JbOg !KgOc !KbOf") \
  X(GROUP,INK_water,"CnNnNcCcCn *EkIkIfEfEk +IjLjLfIfIj *BoDoDmBmBo *BdDdDbBbBd *MoOoOmMmMo *MdOdObMbMd") \
  X(BREAK,INK_water,"*BoHoHjBjBo +JhOhObJbJh KkOo LoOoOl BeBbEb BbGg") \
  X(FRONT,INK_aero,"BhBlEl *EiKiKcEcEi :FhJh !MmMg !JkMnPkJk JpPp") \
  X(FORW,INK_aero,"BhBlEl *EiKiKcEcEi :FhJh !MmMg !JkMnPkJk") \
  X(BACKW,INK_aero,"*BlHlHfBfBl :CkGk EeEcKcKh !MkMe !JgMdPgJg") \
  X(BACK,INK_aero,"*BlHlHfBfBl :CkGk EeEcKcKh !MkMe !JgMdPgJg JbPb") \
  X(SMOOTH,INK_blue,"Cd^DoNm +BeDeDcBcBe +MnOnOlMlMn !CgCmJm #CmCm") \
  X(STRAIGHT,INK_blue,"CdNm +BeDeDcBcBe +MnOnOlMlMn") \
  X(UNION,INK_mint,"*BnJnJjOjObFbFfBfBn :CmIm !HdMd") \
  X(PUNCH,INK_mint,"*BnJnJjFjFfBfBn !LjOjOh !OeObMb !JbFbFd") \
  X(SECT,INK_mint,"BnJnJjFjFfBfBn JjOjObFbFfJfJj +FjJjJfFfFj") \
  X(PATHXOR,INK_mint,"*BnJnJjFjFfBfBn +JjOjObFbFfJfJj") \
  X(PATHJOIN,INK_mint,"BdFlKlOd *DnGnGkDkDn *JnMnMkJkJn !GfJf !HhHd") \
  X(PATHCOMPOUND,INK_mint,"*BoOoObBbBo :Hl)Ki(Hf)Ei(Hl Hl)Ki(Hf)Ei(Hl") \
  X(PATHSEPARATE,INK_mint,"*BoIoIhBhBo +Lh)Oe(Lb)Ie(Lh LlOlOo BbBeEe") \
  X(PATHREVERSE,INK_mint,"Ce^DlMl *BfDfDdBdBf +KoOlKiKo IeOe KgIeKc") \
  X(PATHOPEN,INK_mint,"DfCmNmMf +BfEfEcBcBf +LfOfOcLcLf") \
  X(PATHCLOSE,INK_mint,"*DeCmNmMeDe *BfEfEcBcBf *LfOfOcLcLf !FeKe") \
  X(PATHWIND,INK_mint,"*In)Oh(Ib)Ch(In +Ij)Kh(If)Gh(Ij !FoJnGkFo") \
  X(ALEFT,INK_blue,"BoBb *DmNmNjDjDm +DgJgJdDdDg") \
  X(ACENT,INK_blue,"HoHb *CmMmMjCjCm +EgKgKdEdEg") \
  X(ARIGHT,INK_blue,"OoOb *CmMmMjCjCm +GgMgMdGdGg") \
  X(DISTH,INK_blue,"*BlDlDeBeBl +GnJnJcGcGn *MlOlOeMeMl EiFi KiLi") \
  X(ATOP,INK_blue,"BoOo *DmDcGcGmDm +JmJgMgMmJm") \
  X(AMID,INK_blue,"BiOi *DnDdGdGnDn +JlJfMfMlJl") \
  X(ABOT,INK_blue,"BbOb *DnDdGdGnDn +JjJdMdMjJj") \
  X(DISTV,INK_blue,"*EoEmLmLoEo +CjCgNgNjCj *EdEbLbLdEd HlHk HfHe") \
  X(PPERF,INK_good,"*BdBiFiFmKmKkHkHgDgDdBd !HeKbPi !HfKcPj") \
  X(PPREV,INK_gold,"*ImOmOdIdIm :JlNl +BhGmGdBh") \
  X(PNEXT,INK_gold,"*BmHmHdBdBm :ClGl +OhJmJdOh") \
  X(PMAP,INK_gold,"*BoJoJiBiBo CeGe EgGeEc *IgKgKcIcIg +MgOgOcMcMg :CnIn") \
  X(PWRAP,INK_blue,"*ElLlLeEeEl ChCnIn !HpKnHlHp NiNcHc !IeFcIaIe") \
  X(REMOVE,INK_stop,"GbCbCoLoLj FoFb !JgOb !JbOg !KgOc !KbOf") \
  X(UNKEY,INK_stop,"DnDc LnLj *Hl)Jj(Hh)Fj(Hl !JgOb !JbOg !KgOc !KbOf") \
  X(SHAPE,INK_violet,"*Ek)Hh(Ee)Bh(Ek +IdLlPdId EnJn IoKnIm") \
  X(UNTWEEN,INK_stop,"BiNi KmOiKe !DlJf !DfJl") \
  X(FCUT,INK_blue,"*IoOoOiIiIo LnLj +Df)Fd(Db)Bd(Df +Kf)Md(Kb)Id(Kf EfIk JfCn") \
  X(FCOPY,INK_blue,"EeBeBoKoKm *FlOlObFbFl IlIb !LfMf :GkHk") \
  X(FPASTE,INK_steel,"DbBbBmMmMk +EoJoJlElEo *FiOiObFbFi IiIb LiLb") \
  X(FREV,INK_blue,"*BjEjEcBcBj +GjJjJcGcGj *LjOjOcLcLj CmOm !CmFoFkCm") \
  X(Z100,INK_water,ICO_LENS " EkGlGh EhIh") \
  X(RULER,INK_gold,"*BoOoOkFkFbBbBo EoEn HoHm KoKn BkCk BiDi BfCf !IhIb !GfOf") \
  X(GUIDECLEAR,INK_stop,"EoEb BkOk KoKi BfGf !JgOb !JbOg !KgOc !KbOf") \
  X(TOUCH,INK_aero,"BhBnOnOh EbLb *FcCg^CiFfFk^GmHkHh^OiMeLbFb !HhHf") \
  X(LEFTY,INK_aero,"+JoOoObJbJo JjOj JfOf *BcBfGlIjEdBc FjHh") \
  X(PALL,INK_water,"*BnOnOcBcBn BkOk :CmNm FjFc JjJc !KjNjNgKgKj") \
  X(LBRUSH,INK_gold,ICO_BRUSH " CgCoJo :DnGn") \
  X(LCOLOR,INK_vivid,"*BnGnGiBiBn +InNnNiIiIn +BgGgGbBbBg *IgNgNbIbIg :CmFm :JfMf") \
  X(LGRAD,INK_navy,"*BnOnOfBfBn :CmEmEgCgCm !GmImIgGgGm #BbDeFbBb !KbMeObKb") \
  X(LGRAIN,INK_slate,"*BoOoObBbBo :DmEm !HlIl :KnLn :EhFh !KiLi !HfIf !CdDd !LdMd") \
  X(LSTYLE,INK_gold,"*FnHjLjIgJcFeBcCgAjEjFn LnOnOcLc !MhMf") \
  X(ABOUT,INK_water,"*Ho)Ni(Hc)Bi(Ho :GjHjHe :FeJe :HlHl") \
  X(SMALLER,INK_blue,"*Fk)Ih(Fe)Ch(Fk KhPh") \
  X(LARGER,INK_blue,"*Fl)Jh(Fd)Bh(Fl KhPh MkMe") \
  X(F_HUE,INK_vivid,"*Ho)Lk(Hg)Dk(Ho +Ej)If(Eb)Af(Ej *Lj)Pf(Lb)Hf(Lj :GmIm") \
  X(F_BRIGHT,INK_fire,"*Hl)Ki(Hf)Ei(Hl HdHb MiOi CiAi HnHp LmMn LeMd DmCn DeCd :GjHj") \
  X(F_CURVE,INK_blue,"BoBbOb !De^IeIi^ImOn *HjJjJhHhHj #DeDe #OnOn") \
  X(F_BLUR,INK_violet,"*Il)Mh(Id)Eh(Il :GiHj !BjCj !CeDe !GnHn !MmNm !LcMc !NgOg !FbGb") \
  X(F_SHARP,INK_blue,"*BcInOcBc !InOcIeIn :EeHj") \
  X(F_INVERT,INK_ink,"*BoOoObBbBo !BoOoBbBo #Fm)Hk(Fi)Dk(Fm :Kh)Mf(Kd)If(Kh") \
  X(F_GRAY,INK_mono,"*BnOnOcBcBn :CmFmFdCdCm !GmJmJdGdGm") \
  X(F_LINEART,INK_ink,ICO_SKETCH) \
  X(F_POSTER,INK_cyan,"*BdBmOmOdBd !CeGjJfNkNeCe :El)Fk(Ej)Dk(El") \
  X(F_LEVELS,INK_blue,"BcOc *BeBhDhDkFkFnHnHiJiJlLlLgOgOeBe !FfFj") \
  X(F_AUTO,INK_gold,"+BcBgEgEjHjHfKfKhOhOcBc *LpMmPlMkLiKkHlKmLp") \
  X(F_EXPOSE,INK_mono,"*BoOoObBbBo :BoOoBbBo DkHk FmFi :IfMf") \
  X(F_BALANCE,INK_gold,"HoHc BlNl EbKb *DlAfGfDl +LlIfOfLl") \
  X(F_VIBRANCE,INK_violet,"*HoOjLbDbAjHo !HoJiHdFiHo :CjFm") \
  X(F_THRESHOLD,INK_ink,"*BnOnOcBcBn :CdCmLmLkIkIhFhFdCd") \
  X(F_GRADMAP,INK_cyan,"*BnOnOiBiBn :CmFmFjCjCm !KmNmNjKjKm CeNe KgNeKb") \
  X(F_TINT,INK_cyan,"*Io^NiNf^NbIb^DbDf^DiIo !FgLg :GjHk") \
  X(F_SEPIA,INK_photo,"*BoOoObBbBo +DmMmMeDeDm DgGjJgLi :KkKk") \
  X(F_GRAIN,INK_slate,"*BoOoObBbBo EoEb LoLb :CmCm :NmNm :CiCi :NiNi :CeCe :NeNe !GmGm !JlJl !IiIi !GgGg !JdJd") \
  X(F_MOSAIC,INK_violet,"*BoFoFjBjBo +HoOoOjHjHo +BhIhIbBbBh *KhOhObKbKh") \
  X(F_HALFTONE,INK_mono,"#Cp)En(Cl)An(Cp #Ci)Dh(Cg)Bh(Ci #Cd)Dc(Cb)Bc(Cd #Io)Jn(Im)Hn(Io #Ii)Jh(Ig)Hh(Ii #IcIc #No)On(Nm)Mn(No #NhNh #NcNc") \
  X(F_DITHER,INK_slate,"#BoCoCnBnBo #HoIoInHnHo !NoOoOnNnNo #ElFlFkEkEl !KlLlLkKkKl #BiCiChBhBi !HiIiIhHhHi !NiOiOhNhNi !EfFfFeEeEf !KfLfLeKeKf !BcCcCbBbBc !HcIcIbHbHc !NcOcObNbNc") \
  X(F_MOTION,INK_water,"BlGl AhEh CdGd *Kl)Oh(Kd)Gh(Kl :JjLj") \
  X(F_RADIAL,INK_violet,"*Hl)Ki(Hf)Ei(Hl Bj^BoIo Nh^NcGc !NkLn !CgEd") \
  X(F_BLOOM,INK_fire,"*IoKjPhKfIaGfBhGjIo :HhJh !BnEn !DoDl !NcNc") \
  X(F_UNSHARP,INK_navy,"ClCoFo KoNoNl CfCbFb KbNbNf *EeIlLeEe :HgIi") \
  X(F_MEDIAN,INK_mint,"*Hm)Li(He)Di(Hm :FiJi :HkHg #BnBn #BdBd #NnNn #NdNd") \
  X(F_EDGES,INK_blue,"BdBmOmOdBd DfGjIgKiMf !LkLk") \
  X(F_EMBOSS,INK_slate,"*BjHoOjOfHbBfBj +BjHoOjHfBj HfHb :DjHm") \
  X(F_STROKE,INK_blue,"+BoOoObBbBo *ElLlLeEeEl") \
  X(F_SHADOW,INK_slate,"#FeKeKkOkObFbFe +BoKoKfBfBo :CnJn") \
  X(F_SWIRL,INK_violet,"Hi^HkKj^NeHe^BeDk^FpLn^PlOg^NbGb !BgCe") \
  X(F_RIPPLE,INK_water,"Bl^EpIl^LhOl !Bh^ElIh^LdOh Be^EiIe^LaOe") \
  X(F_CA,INK_cyan,"*Fn)Ki(Fd)Ai(Fn !Kn)Pi(Kd)Fi(Kn :Hm)Li(He)Di(Hm Hm)Li(He)Di(Hm") \
  X(F_VIGNETTE,INK_slate,"*BnOnOcBcBn !Hn)Mi(Hd)Ci(Hn :Hl)Ki(Hf)Ei(Hl") \
  X(CLOCK,INK_blue,"*Hn)Nh(Hb)Bh(Hn HlHhKf FpJp MnOl !HhHh") \
  X(TAG,INK_gold,"*BnInOhIbBiBn :El)Fk(Ej)Dk(El !HgKj") \
  X(TAGPLAY,INK_leaf,"*BnInOhIbBiBn :EkEk #GkKhGfGk") \
  X(NEWFRAME,INK_good,"HbCbCoLoLj FoFb !IeOe !LhLb") \
  X(SPRITE,INK_mint,"*FnFlKlKnMnMkOkOdLdLfJfJdGdGfEfEdBdBkDkDnFn #EjFjFiEiEj #JjKjKiJiJj !FbKb") \
  X(CANVAS,INK_aero,"*DmMmMdDdDm BoFo BkBo KbObOf !BoGj !JgOb") \
  X(XFORM,INK_aero,"*CnNnNcCcCn +BoDoDmBmBo +BdDdDbBbBd +MoOoOmMmMo +MdOdObMbMd GhJh HjHf") \
  X(ZOOMIN,INK_water,ICO_LENS " EjIj GlGh") \
  X(ZOOMOUT,INK_water,ICO_LENS " EjIj") \
  X(GUIDES,INK_blue,"EoEb BkOk KoKb BfOf *EkKkKfEfEk") \
  X(DOC,INK_aero,ICO_PAGE " !FgKg !FeJe") \
  X(DOCS,INK_aero,"CfBfBoJo *EmLmOjObEbEm !GhMh !GfMf LmLjOj") \
  X(DOWNLOAD,INK_good,"+FoKoKiOiIdBiFiFo BdBbObOd") \
  X(INPUT,INK_steel,"*CkMkOcBcCk +GgKnMoMlIfFeGg #DhDh") \
  X(TOOLSET,INK_aero,"*BiEmLmOiOcBcBi BhOh +FnKnKlFlFn +GiJiJfGfGi") \
  X(BRUSHES,INK_gold,"DgBoEoGg +IgLoOnKfIg *ChNhLbEbCh :FfFd") \
  X(PAINTS,INK_vivid,"*En)Hk(Eh)Bk(En +Ln)Ok(Lh)Ik(Ln +Hh)Ke(Hb)Ee(Hh :DlEl :KlLl :GfHf") \
  X(SHADES,INK_water,"*BmOmOdBdBm :ClFlFeCeCl !KlNlNeKeKl") \
  X(SYMBOL,INK_mint,"*HoOiHbBiHo +EiHlKiHfEi :HkIj") \
  X(FLOW,INK_violet,"DoMoMj DbMbMg +BpFpFmBmBp *BdFdFaBaBd *Mk)Oi(Mg)Ki(Mk !DkDf !BhDfFh") \
  X(TWEENPLAY,INK_violet,"*Dj)Fh(Df)Bh(Dj *KkPkPfKfKk GhJh HjJhHf") \
  X(FILEPIN,INK_aero,"+FoNoLmLjOgDgGjGmFo IfGb :HmHk") \
  X(SAMPLE,INK_gold,"*Hn)Mi(Hd)Ci(Hn +Hk)Ji(Hg)Fi(Hk HpHl AiDi LiOi HeHb") \
  X(RESELECT,INK_aero,"BlBoEo LoOoOl BeBbEb LbObOe HoIo HbIb BiBh OiOh Fg^DjHk^LkKfIf JhLfMh") \
  X(REFINE,INK_water,"BlBoEo LoOoOl BeBbEb LbObOe HoIo HbIb BiBh OiOh *Gl)Ji(Gf)Di(Gl IgLd :FjGj") \
  X(POLYGON,INK_gold,"*ClMnOfGbCl +BmDmDkBkBm +LoNoNmLmLo +FcHcHaFaFc +NgPgPeNeNg") \
  X(FILLFG,INK_ink,"+IhOhObIbIh *BoKoKfBfBo :CnJn") \
  X(FILLBG,INK_ink,"*BoHoHiBiBo +FkOkObFbFk :GjNj") \
  X(SWATCHES,INK_vivid,"+BnEnEjBjBn *GnJnJjGjGn #LnOnOjLjLn *BhEhEdBdBh +GhJhJdGdGh *LhOhOdLdLh") \
  X(SHEET,INK_aero,"*BoOoObBbBo FoFb KoKb BiOi !ClDl !CfDf !HlIl !HfIf !MlNl !MfNf") \
  X(FRAMESET,INK_aero,"*BnOnOcBcBn FnFc KnKc !ClDl !HfIf !MiNi") \
  X(VZERO,INK_water,"06O^0I4A^82G2^S2TEWERMLEPE^O6G6^666E^6I9L 09IFALIHIHODODI BcOc") \
  X(LICENCE,INK_photo,"*DoNoNcDcDo GlLl GjKj !GbHfKfMbJcGb +Jh)Lf(Jd)Hf(Jh") \
  X(PIXELSET,INK_mint,"*CnFnFkCkCn +GnJnJkGkGn *KnNnNkKkKn +CjFjFgCgCj *GjJjJgGgGj +KjNjNgKgKj *CfFfFcCcCf +GfJfJcGcGf *KfNfNcKcKf") \
  X(NEWFOLD,INK_gold,"GcBcBnGnIlOlOi BiMi !IeOe !LhLb") \
  X(OUTLINE,INK_mint,"*BdImNiGbBd :EeIj +HnJnJlHlHn +MjOjOhMhMj +BeDeDcBcBe +FcHcHaFaFc") \
  X(SOURCE,INK_mint,"*Hn)Mi(Hd)Ci(Hn HpHb AiOi +Hj)Ii(Hh)Gi(Hj") \
  X(HISTORY,INK_water,"01G1458^91H1)VG(HV)3I8I(HQ)QG(H6^C69CDG 13E395B^A3H3)TG(HT^7T5J6J^8SHS)SG(H4^A47C9E IlIhLf") \
  X(LEFT,INK_aero,"0K8CGKO") \
  FILTER_ART(X)
