#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define SERVER_HOST "127.0.0.1"
#define SERVER_PORT 5556
#define BUFFER_SIZE 4096

// Parite biti hesaplar
void parityHesapla(const char *data, char *result, int even) {
    int len = strlen(data);
    for (int i = 0; i < len; i++) {
        int ascii_val = (unsigned char)data[i];
        int ones = 0;
        
        // 1'leri say
        for (int j = 0; j < 8; j++) {
            if (ascii_val & (1 << j)) {
                ones++;
            }
        }
        
        if (even) {
            result[i] = (ones % 2 == 0) ? '0' : '1';
        } else {
            result[i] = (ones % 2 == 0) ? '1' : '0';
        }
    }
    result[len] = '\0';
}

// 2D Parite hesaplar
void parityHesapla2d(const char *data, char *result) {
    int len = strlen(data);
    char binary_data[BUFFER_SIZE * 8 + 1] = {0};
    int binary_len = 0;
    
    // Veriyi binary'ye çevir
    for (int i = 0; i < len; i++) {
        for (int j = 7; j >= 0; j--) {
            binary_data[binary_len++] = ((unsigned char)data[i] & (1 << j)) ? '1' : '0';
        }
    }
    binary_data[binary_len] = '\0';
    
    // 8 bitlik bloklara böl
    int num_rows = (binary_len + 7) / 8;
    char rows[num_rows][9];
    
    for (int i = 0; i < num_rows; i++) {
        for (int j = 0; j < 8; j++) {
            int idx = i * 8 + j;
            rows[i][j] = (idx < binary_len) ? binary_data[idx] : '0';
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
void calculate_crc16(const char *data, char *result) {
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
void calculate_hamming(const char *data, char *result) {
    int len = strlen(data);
    int result_idx = 0;
    
    for (int i = 0; i < len; i++) {
        unsigned char byte = (unsigned char)data[i];
        
        // Her bayt için 2 hamming kodu (4'er bitlik bloklar)
        for (int block = 0; block < 2; block++) {
            int d[4];
            for (int j = 0; j < 4; j++) {
                int bit_pos = block * 4 + (3 - j);
                d[j] = (byte & (1 << bit_pos)) ? 1 : 0;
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
void calculate_checksum(const char *data, char *result) {
    int len = strlen(data);
    unsigned int total = 0;
    
    for (int i = 0; i < len; i += 2) {
        unsigned short word;
        if (i + 1 < len) {
            word = ((unsigned char)data[i] << 8) + (unsigned char)data[i + 1];
        } else {
            word = (unsigned char)data[i] << 8;
        }
        
        total += word;
        total = (total & 0xFFFF) + (total >> 16);
    }
    
    unsigned short checksum = ~total & 0xFFFF;
    sprintf(result, "%04X", checksum);
}

// Sunucudan gelen veriyi işle
void handle_connection(int client_sock) {
    char packet[BUFFER_SIZE];
    char data[BUFFER_SIZE];
    char method[50];
    char incoming_control[BUFFER_SIZE];
    char computed_control[BUFFER_SIZE] = {0};
    
    // Paketi al
    int recv_len = recv(client_sock, packet, BUFFER_SIZE - 1, 0);
    if (recv_len <= 0) {
        close(client_sock);
        return;
    }
    packet[recv_len] = '\0';
    
    printf("\n--- Alınan Paket ---\n");
    printf("Ham Paket: %s\n\n", packet);
    
    // Paketi parçala
    char *token1 = strtok(packet, "|");
    char *token2 = strtok(NULL, "|");
    char *token3 = strtok(NULL, "|");
    
    if (!token1 || !token2 || !token3) {
        printf("Hatalı paket formatı!\n");
        close(client_sock);
        return;
    }
    
    strcpy(data, token1);
    strcpy(method, token2);
    strcpy(incoming_control, token3);
    
    // Yönteme göre kontrol bilgisini hesapla
    if (strcmp(method, "PARITY_EVEN") == 0) {
        parityHesapla(data, computed_control, 1);
    } else if (strcmp(method, "PARITY_ODD") == 0) {
        parityHesapla(data, computed_control, 0);
    } else if (strcmp(method, "2D_PARITY") == 0) {
        parityHesapla2d(data, computed_control);
    } else if (strcmp(method, "CRC16") == 0) {
        calculate_crc16(data, computed_control);
    } else if (strcmp(method, "HAMMING") == 0) {
        calculate_hamming(data, computed_control);
    } else if (strcmp(method, "CHECKSUM") == 0) {
        calculate_checksum(data, computed_control);
    } else {
        printf("Bilinmeyen yöntem: %s\n", method);
        close(client_sock);
        return;
    }
    
    // Karşılaştırma yap
    int is_correct = (strcmp(incoming_control, computed_control) == 0);
    const char *status = is_correct ? "VERİ DOĞRU ✓" : "VERİ BOZULDU ✗";
    
    // Sonuçları yazdır
    printf("============================================================\n");
    printf("Alınan Veri                : %s\n", data);
    printf("Yöntem                     : %s\n", method);
    printf("Gönderilen Kontrol Bilgisi : %s\n", incoming_control);
    printf("Hesaplanan Kontrol Bilgisi : %s\n", computed_control);
    printf("Durum                      : %s\n", status);
    printf("============================================================\n");
    
    close(client_sock);
}

int main() {
    printf("=== CLIENT 2 - ALICI + HATA DENETLEYİCİ ===\n");
    printf("Sunucu %s:%d adresinde dinleniyor...\n\n", SERVER_HOST, SERVER_PORT);
    
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        perror("Socket oluşturulamadı");
        return 1;
    }
    
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind hatası");
        close(server_sock);
        return 1;
    }
    
    if (listen(server_sock, 5) < 0) {
        perror("Listen hatası");
        close(server_sock);
        return 1;
    }
    
    printf("Sunucudan gelen veri bekleniyor...\n");
    
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        int client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_len);
        if (client_sock < 0) {
            perror("Accept hatası");
            continue;
        }
        
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
        printf("\n[+] Bağlantı alındı: %s:%d\n", client_ip, ntohs(client_addr.sin_port));
        
        handle_connection(client_sock);
    }
    
    close(server_sock);
    return 0;
}