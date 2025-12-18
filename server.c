#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <time.h>

#define SERVER_HOST "127.0.0.1"
#define SERVER_PORT 5555
#define CLIENT2_PORT 5556
#define BUFFER_SIZE 4096

// Rastgele bir bit çevirir
void bit_flip(char *data) {
    int len = strlen(data);
    if (len == 0) return;
    
    int char_idx = rand() % len;
    int bit_idx = rand() % 8;
    
    data[char_idx] ^= (1 << bit_idx);
}

// Rastgele bir karakteri değiştirir
void character_substitution(char *data) {
    int len = strlen(data);
    if (len < 1) return;
    
    int idx = rand() % len;
    data[idx] = 'A' + (rand() % 26);
}

// Rastgele bir karakter siler
void character_deletion(char *data) {
    int len = strlen(data);
    if (len < 2) return;
    
    int idx = rand() % len;
    memmove(&data[idx], &data[idx + 1], len - idx);
}

// Rastgele bir karakter ekler
void character_insertion(char *data) {
    int len = strlen(data);
    if (len == 0) return;
    
    int idx = rand() % (len + 1);
    char new_char = 'a' + (rand() % 26);
    
    memmove(&data[idx + 1], &data[idx], len - idx + 1);
    data[idx] = new_char;
}

// İki bitişik karakterin yerini değiştirir
void character_swapping(char *data) {
    int len = strlen(data);
    if (len < 2) return;
    
    int idx = rand() % (len - 1);
    char temp = data[idx];
    data[idx] = data[idx + 1];
    data[idx + 1] = temp;
}

// Birden fazla bit çevirir
void multiple_bit_flips(char *data) {
    int num_flips = 2 + (rand() % 4);  // 2-5 arası
    for (int i = 0; i < num_flips; i++) {
        bit_flip(data);
    }
}

// Patlama hatası (3-8 ardışık karakteri bozar)
void burst_error(char *data) {
    int len = strlen(data);
    if (len < 3) return;
    
    int max_burst = (len < 8) ? len : 8;
    int burst_length = 3 + (rand() % (max_burst - 2));
    int start_idx = rand() % (len - burst_length + 1);
    
    for (int i = start_idx; i < start_idx + burst_length; i++) {
        data[i] = 'A' + (rand() % 26);
    }
}

// Veriyi seçilen yöntemle bozar
void corrupt_data(char *data, int method_idx, char *method_name) {
    switch(method_idx) {
        case 1:
            bit_flip(data);
            strcpy(method_name, "Bit Flip");
            break;
        case 2:
            character_substitution(data);
            strcpy(method_name, "Karakter Değiştirme");
            break;
        case 3:
            character_deletion(data);
            strcpy(method_name, "Karakter Silme");
            break;
        case 4:
            character_insertion(data);
            strcpy(method_name, "Karakter Ekleme");
            break;
        case 5:
            character_swapping(data);
            strcpy(method_name, "Karakter Yer Değiştirme");
            break;
        case 6:
            multiple_bit_flips(data);
            strcpy(method_name, "Çoklu Bit Çevirme");
            break;
        case 7:
            burst_error(data);
            strcpy(method_name, "Patlama Hatası");
            break;
    }
}

// İstemciyi işle
void* handle_client(void *arg) {
    int client_sock = *(int*)arg;
    free(arg);
    
    char packet[BUFFER_SIZE];
    char data[BUFFER_SIZE];
    char method[50];
    char control_info[BUFFER_SIZE];
    
    // Client 1'den veriyi al
    int recv_len = recv(client_sock, packet, BUFFER_SIZE - 1, 0);
    if (recv_len <= 0) {
        close(client_sock);
        return NULL;
    }
    packet[recv_len] = '\0';
    
    printf("\n--- Alınan Paket ---\n");
    printf("Ham Paket: %s\n", packet);
    
    // Paketi parçala
    char *token1 = strtok(packet, "|");
    char *token2 = strtok(NULL, "|");
    char *token3 = strtok(NULL, "|");
    
    if (!token1 || !token2 || !token3) {
        printf("Hatalı paket formatı!\n");
        close(client_sock);
        return NULL;
    }
    
    strcpy(data, token1);
    strcpy(method, token2);
    strcpy(control_info, token3);
    
    printf("Veri: %s\n", data);
    printf("Yöntem: %s\n", method);
    printf("Kontrol Bilgisi: %s\n", control_info);
    
    // Hata enjeksiyonu
    printf("\n--- Hata Enjeksiyonu ---\n");
    int corruption_choice = 1 + (rand() % 7);
    char corruption_method[50];
    
    corrupt_data(data, corruption_choice, corruption_method);
    printf("Kullanılan Yöntem: %s\n", corruption_method);
    printf("Bozulmuş Veri: %s\n", data);
    
    // Bozulmuş paketi oluştur
    char corrupted_packet[BUFFER_SIZE * 2];
    sprintf(corrupted_packet, "%s|%s|%s", data, method, control_info);
    
    // Client 2'ye gönder
    int client2_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (client2_sock < 0) {
        perror("Client 2 socket oluşturulamadı");
        close(client_sock);
        return NULL;
    }
    
    struct sockaddr_in client2_addr;
    client2_addr.sin_family = AF_INET;
    client2_addr.sin_port = htons(CLIENT2_PORT);
    inet_pton(AF_INET, SERVER_HOST, &client2_addr.sin_addr);
    
    if (connect(client2_sock, (struct sockaddr*)&client2_addr, sizeof(client2_addr)) < 0) {
        perror("Client 2'ye bağlanılamadı");
        close(client2_sock);
        close(client_sock);
        return NULL;
    }
    
    send(client2_sock, corrupted_packet, strlen(corrupted_packet), 0);
    printf("\n✓ Bozulmuş paket Client 2'ye iletildi!\n");
    
    close(client2_sock);
    close(client_sock);
    
    return NULL;
}

int main() {
    srand(time(NULL));
    
    printf("=== SERVER - ARA DÜĞÜM + VERİ BOZUCU ===\n");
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
    
    printf("Client 1'den gelen bağlantı bekleniyor...\n");
    
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        int *client_sock = malloc(sizeof(int));
        *client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_len);
        
        if (*client_sock < 0) {
            perror("Accept hatası");
            free(client_sock);
            continue;
        }
        
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
        printf("\n[+] Bağlantı kabul edildi: %s:%d\n", client_ip, ntohs(client_addr.sin_port));
        
        pthread_t thread;
        pthread_create(&thread, NULL, handle_client, client_sock);
        pthread_detach(thread);
    }
    
    close(server_sock);
    return 0;
}