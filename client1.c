#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define SERVER_HOST "127.0.0.1"
#define SERVER_PORT 5555
#define BUFFER_SIZE 4096

// Parite biti hesaplar
void parityHesapla(const char *data, char *result, int even) {
    int len = strlen(data);
    for (int i = 0; i < len; i++) {
        int asciiDegeri = (unsigned char)data[i];
        int birler = 0;
        
        // 1'leri say
        for (int j = 0; j < 8; j++) {
            if (asciiDegeri & (1 << j)) {
                birler++;
            }
        }
        
        if (even) {
            result[i] = (birler % 2 == 0) ? '0' : '1';
        } else {
            result[i] = (birler % 2 == 0) ? '1' : '0';
        }
    }
    result[len] = '\0';
}

// 2D Parite hesaplar
void parityHesapla2d(const char *data, char *result) {
    int len = strlen(data);
    char binaryVeri[BUFFER_SIZE * 8 + 1] = {0};
    int binary_len = 0;
    
    // Veriyi binary'ye çevir
    for (int i = 0; i < len; i++) {
        for (int j = 7; j >= 0; j--) {
            binaryVeri[binary_len++] = ((unsigned char)data[i] & (1 << j)) ? '1' : '0';
        }
    }
    binaryVeri[binary_len] = '\0';
    
    // 8 bitlik bloklara böl
    int num_rows = (binary_len + 7) / 8;
    char rows[num_rows][9];
    
    for (int i = 0; i < num_rows; i++) {
        for (int j = 0; j < 8; j++) {
            int idx = i * 8 + j;
            rows[i][j] = (idx < binary_len) ? binaryVeri[idx] : '0';
        }
        rows[i][8] = '\0';
    }
    
    // Satır pariteleri
    int result_idx = 0;
    for (int i = 0; i < num_rows; i++) {
        int count = 0;
        for (int j = 0; j < 8; j++) {
            if (rows[i][j] == '1') count++;
        }
        result[result_idx++] = (count % 2) ? '1' : '0';
    }
    
    // Sütun pariteleri
    for (int col = 0; col < 8; col++) {
        int count = 0;
        for (int row = 0; row < num_rows; row++) {
            if (rows[row][col] == '1') count++;
        }
        result[result_idx++] = (count % 2) ? '1' : '0';
    }
    
    result[result_idx] = '\0';
}

// CRC-16 hesaplar
void crc16Hesapla(const char *data, char *result) {
    unsigned short polynomial = 0x1021;
    unsigned short crc = 0xFFFF;
    int len = strlen(data);
    
    for (int i = 0; i < len; i++) {
        unsigned char byte = (unsigned char)data[i];
        crc ^= (byte << 8);
        
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ polynomial;
            } else {
                crc = crc << 1;
            }
            crc &= 0xFFFF;
        }
    }
    
    sprintf(result, "%04X", crc);
}

// Hamming kodu hesaplar (7,4 Hamming)
void hammingHesapla(const char *data, char *result) {
    int len = strlen(data);
    int result_idx = 0;
    
    for (int i = 0; i < len; i++) {
        unsigned char byte = (unsigned char)data[i];
        
        // Her bayt için 2 hamming kodu (4'er bitlik bloklar)
        for (int block = 0; block < 2; block++) {
            int d[4];
            for (int j = 0; j < 4; j++) {
                int bitYer = block * 4 + (3 - j);
                d[j] = (byte & (1 << bitYer)) ? 1 : 0;
            }
            
            // Hamming kontrol bitleri
            int p1 = d[0] ^ d[1] ^ d[3];
            int p2 = d[0] ^ d[2] ^ d[3];
            int p3 = d[1] ^ d[2] ^ d[3];
            
            result[result_idx++] = p1 + '0';
            result[result_idx++] = p2 + '0';
            result[result_idx++] = d[0] + '0';
            result[result_idx++] = p3 + '0';
            result[result_idx++] = d[1] + '0';
            result[result_idx++] = d[2] + '0';
            result[result_idx++] = d[3] + '0';
        }
    }
    result[result_idx] = '\0';
}

// Internet Checksum hesaplar
void checksumHesapla(const char *data, char *result) {
    int len = strlen(data);
    unsigned int toplam = 0;
    
    for (int i = 0; i < len; i += 2) {
        unsigned short word;
        if (i + 1 < len) {
            word = ((unsigned char)data[i] << 8) + (unsigned char)data[i + 1];
        } else {
            word = (unsigned char)data[i] << 8;
        }
        
        toplam += word;
        toplam = (toplam & 0xFFFF) + (toplam >> 16);
    }
    
    unsigned short checksum = ~toplam & 0xFFFF;
    sprintf(result, "%04X", checksum);
}

int main() {
    char data[BUFFER_SIZE];
    char control_info[BUFFER_SIZE] = {0};
    char method[50];
    int choice;
    
    printf("=== CLIENT 1 - VERİ GÖNDERİCİ ===\n\n");
    
    // Kullanıcıdan metin al
    printf("Göndermek istediğiniz metni girin: ");
    fgets(data, BUFFER_SIZE, stdin);
    data[strcspn(data, "\n")] = '\0';  // Yeni satır karakterini kaldır
    
    // Hata tespit yöntemini seç
    printf("\nHata Tespit Yöntemleri:\n");
    printf("1. Parity Bit (Çift)\n");
    printf("2. Parity Bit (Tek)\n");
    printf("3. 2D Parity\n");
    printf("4. CRC-16\n");
    printf("5. Hamming Code\n");
    printf("6. Internet Checksum\n");
    
    printf("\nYöntem seçin (1-6): ");
    scanf("%d", &choice);
    
    // Kontrol bilgisini hesapla
    switch(choice) {
        case 1:
            strcpy(method, "PARITY_EVEN");
            parityHesapla(data, control_info, 1);
            break;
        case 2:
            strcpy(method, "PARITY_ODD");
            parityHesapla(data, control_info, 0);
            break;
        case 3:
            strcpy(method, "2D_PARITY");
            parityHesapla2d(data, control_info);
            break;
        case 4:
            strcpy(method, "CRC16");
            crc16Hesapla(data, control_info);
            break;
        case 5:
            strcpy(method, "HAMMING");
            hammingHesapla(data, control_info);
            break;
        case 6:
            strcpy(method, "CHECKSUM");
            checksumHesapla(data, control_info);
            break;
        default:
            printf("Geçersiz seçim!\n");
            return 1;
    }
    
    // Paketi oluştur
    char packet[BUFFER_SIZE * 2];
    sprintf(packet, "%s|%s|%s", data, method, control_info);
    
    printf("\n--- Gönderilen Paket ---\n");
    printf("Veri: %s\n", data);
    printf("Yöntem: %s\n", method);
    printf("Kontrol Bilgisi: %s\n", control_info);
    
    // Socket oluştur
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket oluşturulamadı");
        return 1;
    }
    
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    
    if (inet_pton(AF_INET, SERVER_HOST, &server_addr.sin_addr) <= 0) {
        perror("Geçersiz adres");
        close(sock);
        return 1;
    }
    
    // Sunucuya bağlan
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bağlantı hatası");
        close(sock);
        return 1;
    }
    
    // Veriyi gönder
    if (send(sock, packet, strlen(packet), 0) < 0) {
        perror("Gönderme hatası");
        close(sock);
        return 1;
    }
    
    printf("\n✓ Paket sunucuya gönderildi!\n");
    
    close(sock);
    return 0;
}