#include <stdint.h>
#include <stdbool.h>
#include "../core/ccsds.h"

#define PERIPH_BASE 0x40000000
#define AHB1_OFFSET 0x00020000
#define APB1_OFFSET 0x00000000

#define RCC_BASE (PERIPH_BASE + AHB1_OFFSET + 0x3800)
#define GPIOA_BASE (PERIPH_BASE + AHB1_OFFSET + 0x0000)
#define USART2_BASE (PERIPH_BASE + APB1_OFFSET + 0x4400)

#define RCC_AHB1ENR (*(volatile uint32_t *)(RCC_BASE + 0x30))
#define RCC_APB1ENR (*(volatile uint32_t *)(RCC_BASE + 0x40))

#define GPIOA_MODER (*(volatile uint32_t *)(GPIOA_BASE + 0x00))
#define GPIOA_AFRL (*(volatile uint32_t *)(GPIOA_BASE + 0x20))

#define USART2_SR (*(volatile uint32_t *)(USART2_BASE + 0x00))
#define USART2_DR (*(volatile uint32_t *)(USART2_BASE + 0x04))
#define USART2_BRR (*(volatile uint32_t *)(USART2_BASE + 0x08))
#define USART2_CR1 (*(volatile uint32_t *)(USART2_BASE + 0x0C))

#define SYST_BASE    0xE000E010
#define SYST_CSR     (*(volatile uint32_t *)(SYST_BASE + 0x00))
#define SYST_RVR     (*(volatile uint32_t *)(SYST_BASE + 0x04))
#define SYST_CVR     (*(volatile uint32_t *)(SYST_BASE + 0x08))
#define SYST_CSR_ENABLE   (1u << 0)
#define SYST_CSR_TICKINT  (1u << 1)
#define SYST_CSR_CLKSOURCE (1u << 2)

#define SYST_RVR_1MS  (168000 - 1)

static volatile uint32_t systick_ms = 0;

void SysTick_Handler(void) {
    systick_ms++;
}

static void systick_init(void) {
    SYST_RVR = SYST_RVR_1MS;
    SYST_CVR = 0;
    SYST_CSR = SYST_CSR_ENABLE | SYST_CSR_TICKINT | SYST_CSR_CLKSOURCE;
}

/* SRビット: TXE=7, RXNE=5 */
#define USART_SR_TXE (1 << 7)
#define USART_SR_RXNE (1 << 5)

#define TM_FRAME_LEN 32

/* TMパケット用シーケンスカウンタ (14bit) */
static uint16_t tm_seq_count = 0;   /* APID 1 (echo等) */
static uint16_t tm_seq_count_hk = 0; /* APID 2 (HK) */

static void uart_init(void) {
    RCC_AHB1ENR |= (1 << 0);  // GPIOA clock
    RCC_APB1ENR |= (1 << 17); // USART2 clock

    GPIOA_MODER &= ~(3 << (2 * 2));
    GPIOA_MODER |= (2 << (2 * 2)); // PA2 alternate

    GPIOA_AFRL |= (7 << (4 * 2)); // AF7 = USART2

    USART2_BRR = 0x1117;     // 9600 baud (approx)
    USART2_CR1 |= (1 << 13); // UE
    USART2_CR1 |= (1 << 3);  // TE
    USART2_CR1 |= (1 << 2);  // RE  ← 受信有効化
}

static void uart_putc(uint8_t c) {
    while (!(USART2_SR & USART_SR_TXE))
        ;
    USART2_DR = c;
}

static uint8_t uart_getc(void) {
    while (!(USART2_SR & USART_SR_RXNE))
        ;
    return (uint8_t)(USART2_DR & 0xFF);
}

static void uart_write(const uint8_t *buf, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        uart_putc(buf[i]);
    }
}

static uint8_t mc_frame_count = 0;
static uint8_t vc_frame_count = 0;

/* TM Space Packet を pkt に構成し、その長さ(バイト数)を返す。apid を指定可能。 */
static uint16_t build_tm_space_packet_apid(uint16_t apid, const uint8_t *user_data, uint16_t data_len, uint8_t *pkt) {
    if (data_len > 16)
        data_len = 16;

    /* APID ごとのシーケンスカウンタを選択 */
    uint16_t seq_count = (apid == 0x002) ? tm_seq_count_hk : tm_seq_count;
    uint16_t pkt_len_field = (uint16_t)(data_len - 1);

    /* CCSDS 共通ヘルパで一次ヘッダを構成 */
    ccsds_pack_space_packet_primary_header(
        0, /* version */
        0, /* type(TM) */
        0, /* secHdrFlag */
        apid,
        0x3, /* seqFlags: standalone */
        seq_count,
        pkt_len_field,
        pkt
    );

    if (apid == 0x002)
        tm_seq_count_hk = (tm_seq_count_hk + 1) & 0x3FFF;
    else
        tm_seq_count = (tm_seq_count + 1) & 0x3FFF;

    for (uint16_t i = 0; i < data_len; i++) {
        pkt[6 + i] = user_data[i];
    }

    return (uint16_t)(6 + data_len);
}

/* TM Transfer Frame にSpace Packetを1個だけ入れて送信。apid を指定可能。 */
static void send_tm_frame_apid(uint16_t apid, const uint8_t *user_data, uint16_t data_len) {
    uint8_t sp_pkt[6 + 16] = {0};
    uint16_t sp_len = build_tm_space_packet_apid(apid, user_data, data_len, sp_pkt);

    uint8_t frame[TM_FRAME_LEN] = {0};

    ccsds_pack_tm_frame_primary_header(
        0, /* tf_version */
        0x001, /* scid */
        0, /* vcid */
        0, /* ocf_flag */
        mc_frame_count,
        vc_frame_count,
        0, /* tf_sec_hdr */
        0, /* sync */
        0, /* pkt_order */
        0x3, /* seg_len_id */
        0, /* fhp */
        frame
    );
    mc_frame_count++;
    vc_frame_count++;

    uint16_t max_data = TM_FRAME_LEN - 6; // CRCなし前提
    if (sp_len > max_data)
        sp_len = max_data;

    for (uint16_t i = 0; i < sp_len; i++) {
        frame[6 + i] = sp_pkt[i];
    }
    for (uint16_t i = 6 + sp_len; i < TM_FRAME_LEN; i++) {
        frame[i] = 0;
    }

    uart_write(frame, TM_FRAME_LEN);
}

static void send_tm_frame(const uint8_t *user_data, uint16_t data_len) {
    send_tm_frame_apid(0x001, user_data, data_len);
}

/* 健康状態(HK)データ 8バイト: vbat_mV(2), temp_0.1C(2), uptime_sec(2), status(2) */
#define HK_DATA_LEN 8
#define TC_CMD_GET_HK  0x01
#define TC_CMD_ECHO    0x42

static void send_tm_hk_frame(void) {
    uint8_t hk[HK_DATA_LEN] = {0};

    uint16_t vbat_mV = 3700; /* ダミー: 実機では ADC VBAT、Renode では未実装 */
    int16_t temp_01 = 250; /* ダミー: 実機では ADC Ch18 内部温度、Renode では未実装 */
    static uint32_t last_systick_ms = 0;
    static uint16_t uptime_fallback_sec = 0;
    uint16_t uptime_sec = 0;
    if (systick_ms != last_systick_ms) {
        uptime_sec = (uint16_t)(systick_ms / 1000);
        last_systick_ms = systick_ms;
        uptime_fallback_sec = uptime_sec;
    } else {
        uptime_fallback_sec++;
        uptime_sec = uptime_fallback_sec;
    }
    uint16_t status = 0; /* 0=OK */

    hk[0] = (vbat_mV >> 8) & 0xFF;
    hk[1] = vbat_mV & 0xFF;
    hk[2] = (temp_01 >> 8) & 0xFF;
    hk[3] = (uint8_t)(temp_01 & 0xFF);
    hk[4] = (uptime_sec >> 8) & 0xFF;
    hk[5] = uptime_sec & 0xFF;
    hk[6] = (status >> 8) & 0xFF;
    hk[7] = status & 0xFF;

    send_tm_frame_apid(0x002, hk, HK_DATA_LEN);
}

/*
   TCパケット1個をブロッキングで受信する
   buf: データ部を格納するバッファ
   max_len: バッファサイズ
   out_len: 実際のデータ長が入る
   戻り値: 0=OK, -1=フォーマットエラー（簡易チェック）
*/
static int recv_tc_packet(uint8_t *buf, uint16_t max_len, uint16_t *out_len) {
    uint8_t frame[TM_FRAME_LEN] = {0};

    for (uint16_t i = 0; i < TM_FRAME_LEN; i++) {
        frame[i] = uart_getc();
    }

    uint16_t tf_version = 0;
    uint16_t scid = 0;
    uint8_t vcid = 0, ocf_flag = 0, mc_cnt = 0, vc_cnt = 0;
    uint16_t tf_sec_hdr_flag = 0, sync_flag = 0, pkt_order_flag = 0, seg_len_id = 0, fhp = 0;
    ccsds_unpack_tm_frame_primary_header(
        frame,
        &tf_version,
        &scid,
        &vcid,
        &ocf_flag,
        &mc_cnt,
        &vc_cnt,
        &tf_sec_hdr_flag,
        &sync_flag,
        &pkt_order_flag,
        &seg_len_id,
        &fhp
    );

    if (tf_version != 0 || scid != 0x001 || vcid != 0 || ocf_flag != 0) {
        return -1;
    }
    if (tf_sec_hdr_flag != 0 || sync_flag != 0 || pkt_order_flag != 0 ||
        seg_len_id != 0x3 || fhp != 0) {
        return -1;
    }

    uint8_t *sp = &frame[6];

    uint16_t version, type, secHdrFlag, apid;
    uint16_t seqFlags, seqCount, pkt_len_field;
    ccsds_unpack_space_packet_primary_header(sp, &version, &type, &secHdrFlag, &apid, &seqFlags, &seqCount, &pkt_len_field);

    /* Version=0, Type=1(TC), APID=0x010 のみ許可 */
    if (version != 0 || type != 1 || apid != 0x010) {
        return -1;
    }

    uint16_t data_len = (uint16_t)(pkt_len_field + 1);

    if (data_len > max_len) {
        return -1;
    }

    for (uint16_t i = 0; i < data_len; i++) {
        buf[i] = sp[6 + i];
    }

    *out_len = data_len;
    return 0;
}

int main(void) {
    uart_init();
    systick_init();

    uint8_t tc_data[16] = {0};
    uint16_t tc_len = 0;

    while (true) {
        int r = recv_tc_packet(tc_data, sizeof(tc_data), &tc_len);
        if (r == 0 && tc_len >= 1) {
            if (tc_data[0] == TC_CMD_GET_HK) {
                send_tm_hk_frame();
            } else {
                /* その他(0x42等)はエコー */
                send_tm_frame(tc_data, tc_len);
            }
        }
        /* 失敗したらとりあえずループして再トライ */
        /* TODO: 同期回復処理 */
    }
}
