#ifndef __FONT_UI_H
#define __FONT_UI_H

#include <stdint.h>

/* 1bpp 字形描述：w=字宽(像素)，rb=每行字节数，bits=点阵数据（高位在左） */
typedef struct
{
    uint16_t       w;
    uint8_t        rb;
    const uint8_t *bits;
} UI_Glyph;

#define FONT_BIG_H              48U     /* 大号数字/符号字高 */
#define FONT_CN_H               25U     /* 中文字高 */
#define FONT_CN_GAP              2U     /* 中文字间距 */

#define FONT_BIG_DIGIT_CELL     34U     /* 数字等宽字格 */
#define FONT_BIG_COLON_ADV      16U     /* 冒号占宽 */
#define FONT_BIG_DOT_ADV        14U     /* 小数点占宽 */
#define FONT_BIG_DEG_ADV        24U     /* 度符号占宽 */

/* Font_Big[16] 索引 */
#define BIG_0                   0U
#define BIG_1                   1U
#define BIG_2                   2U
#define BIG_3                   3U
#define BIG_4                   4U
#define BIG_5                   5U
#define BIG_6                   6U
#define BIG_7                   7U
#define BIG_8                   8U
#define BIG_9                   9U
#define BIG_COLON               10U
#define BIG_DOT                 11U
#define BIG_MINUS               12U
#define BIG_DEG                 13U
#define BIG_C                   14U
#define BIG_PERCENT             15U

/* Font_Cn[32] 索引：时间星期一二三四五六日温湿度轻触切换屏幕状态正常检测中未接传感器 */
#define CN_SHI                  0U      /* 时 */
#define CN_JIAN                 1U      /* 间 */
#define CN_XING                 2U      /* 星 */
#define CN_QI                   3U      /* 期 */
#define CN_YI                   4U      /* 一 */
#define CN_ER                   5U      /* 二 */
#define CN_SAN                  6U      /* 三 */
#define CN_SI                   7U      /* 四 */
#define CN_WU                   8U      /* 五 */
#define CN_LIU                  9U      /* 六 */
#define CN_RI                   10U     /* 日 */
#define CN_WEN                  11U     /* 温 */
#define CN_SHI2                 12U     /* 湿 */
#define CN_DU                   13U     /* 度 */
#define CN_QING                 14U     /* 轻 */
#define CN_CHU                  15U     /* 触 */
#define CN_QIE                  16U     /* 切 */
#define CN_HUAN                 17U     /* 换 */
#define CN_PING                 18U     /* 屏 */
#define CN_MU                   19U     /* 幕 */
#define CN_ZHUANG               20U     /* 状 */
#define CN_TAI                  21U     /* 态 */
#define CN_ZHENG                22U     /* 正 */
#define CN_CHANG                23U     /* 常 */
#define CN_JIAN2                24U     /* 检 */
#define CN_CE                   25U     /* 测 */
#define CN_ZHONG                26U     /* 中 */
#define CN_WEI                  27U     /* 未 */
#define CN_JIE                  28U     /* 接 */
#define CN_CHUAN                29U     /* 传 */
#define CN_GAN                  30U     /* 感 */
#define CN_QI2                  31U     /* 器 */

extern const UI_Glyph Font_Big[16];
extern const UI_Glyph Font_Cn[32];

#endif /* __FONT_UI_H */