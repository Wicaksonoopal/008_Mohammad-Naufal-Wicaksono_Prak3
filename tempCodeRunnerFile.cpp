#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <cstdlib>

using namespace std;

const string DB_CUSTOMERS = "customers.csv";
const string DB_SERVICES = "services.csv";
const string DB_MECHANICS = "mechanics.csv"; // [UBAHAN 1] Mengganti ekstensi menjadi .csv

struct Customer {
    string id_customer, nama, nomor_telepon, alamat;
    int umur;
    char gender;
    Customer *prev = NULL, *next = NULL;
};

struct Service {
    string id_service, id_customer, model_mobil, merek_mobil, deskripsi_kendala, nama_montir;
    string tanggal_masuk; 
    string status;        
    Service *prev = NULL, *next = NULL;
};

// --- STACK UNTUK PEMBATALAN ---
struct CancelStack {
    Service data;
    CancelStack *next = NULL;
};
CancelStack *topCancel = NULL;

Customer *headCust = NULL, *tailCust = NULL;
Service *headServ = NULL, *tailServ = NULL; 
Service *headDone = NULL, *tailDone = NULL; 

int totalCustomers = 0;
int totalServices = 0;

string daftarMontir[100];
int countMontir = 0;

string generateId(string prefix, int count);
void insertCustomer(Customer c);
void insertService(Service s);
void insertToDone(Service s);
void loadAllCustomers();
void loadAllServices();
void loadMechanics();
void saveMechanicCSV(string id, string nama); // [UBAHAN 2] Deklarasi fungsi save baru untuk CSV
void saveCustomerCSV(Customer c);
void saveServiceCSV(Service s);
void rewriteServiceCSV();
Customer *findCustomerById(string id);
string findCustomerIdByName(string nama);

void portal_menu();
void admin_menu();
void menu_services();
void all_services();
void new_service(string id_cust_logged_in = "");
void mechanic_job_history();
void all_customers();
void customer_data();
void solve_job();
void add_mechanic();

// Menu Customer Baru
void customer_menu(Customer *loggedInCust, string inputNama, string inputTelp);
void antrian_anda(string id_cust);
void batalkan_servis(string id_cust);
void undo_pembatalan(string id_cust);
void riwayat_servis_customer(string id_cust);

string generateId(string prefix, int count) {
    return prefix + (count < 10 ? "0" : "") + to_string(count);
}

void insertCustomer(Customer c) {
    Customer *baru = new Customer(c);
    if (!headCust) headCust = tailCust = baru;
    else { tailCust->next = baru; baru->prev = tailCust; tailCust = baru; }
    totalCustomers++;
}

void insertService(Service s) {
    Service *baru = new Service(s);
    if (!headServ) headServ = tailServ = baru;
    else { tailServ->next = baru; baru->prev = tailServ; tailServ = baru; }
    totalServices++;
}

void insertToDone(Service s) {
    Service *baru = new Service(s);
    if (!headDone) {
        headDone = tailDone = baru;
    } else {
        baru->next = headDone;
        headDone->prev = baru;
        headDone = baru;
    }
}

// --- FUNGSI STACK ---
void pushCancel(Service s) {
    CancelStack *baru = new CancelStack;
    baru->data = s;
    baru->next = topCancel;
    topCancel = baru;
}

bool popCancel(Service &s) {
    if (!topCancel) return false;
    CancelStack *temp = topCancel;
    s = temp->data;
    topCancel = topCancel->next;
    delete temp;
    return true;
}

void loadAllCustomers() {
    ifstream file(DB_CUSTOMERS);
    string line, token;
    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        Customer c;
        getline(ss, c.id_customer, ',');
        getline(ss, c.nama, ',');
        getline(ss, token, ','); c.umur = token.empty() ? 0 : stoi(token);
        getline(ss, token, ','); c.gender = token.empty() ? '-' : token[0];
        getline(ss, c.nomor_telepon, ',');
        getline(ss, c.alamat, ',');
        insertCustomer(c);
    }
}

void loadAllServices() {
    ifstream file(DB_SERVICES);
    string line;
    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        Service s;
        getline(ss, s.id_service, ',');
        getline(ss, s.id_customer, ',');
        getline(ss, s.model_mobil, ',');
        getline(ss, s.merek_mobil, ',');
        getline(ss, s.deskripsi_kendala, ',');
        getline(ss, s.nama_montir, ',');
        getline(ss, s.tanggal_masuk, ','); 
        getline(ss, s.status, ','); 
        
        if (s.status == "Done") insertToDone(s);
        else insertService(s); 
    }
}

// [UBAHAN 3] Fungsi load dimodifikasi agar bisa membaca pemisah koma (CSV) id_montir,nama_montir
void loadMechanics() {
    ifstream file(DB_MECHANICS);
    string line;
    countMontir = 0;
    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string id, nama;
        getline(ss, id, ',');
        getline(ss, nama, ',');
        
        // Jaga-jaga jika format sebelumnya tidak memiliki koma (hanya nama)
        if (nama.empty()) {
            nama = id;
        }

        if (countMontir < 100) {
            daftarMontir[countMontir++] = nama;
        }
    }
}

// [UBAHAN 4] Fungsi save menyimpan dalam format CSV: id_montir,nama_montir
void saveMechanicCSV(string id, string nama) {
    ofstream file(DB_MECHANICS, ios::app);
    if (file.is_open()) file << id << "," << nama << "\n";
}

void saveCustomerCSV(Customer c) {
    ofstream file(DB_CUSTOMERS, ios::app);
    if (file.is_open()) file << c.id_customer << "," << c.nama << "," << c.umur << "," << c.gender << "," << c.nomor_telepon << "," << c.alamat << "\n";
}

void saveServiceCSV(Service s) {
    ofstream file(DB_SERVICES, ios::app);
    if (file.is_open()) file << s.id_service << "," << s.id_customer << "," << s.model_mobil << "," << s.merek_mobil << "," << s.deskripsi_kendala << "," << s.nama_montir << "," << s.tanggal_masuk << "," << s.status << "\n";
}

void rewriteServiceCSV() {
    ofstream file(DB_SERVICES, ios::trunc); 
    for (Service *s = headServ; s != NULL; s = s->next)
        file << s->id_service << "," << s->id_customer << "," << s->model_mobil << "," << s->merek_mobil << "," << s->deskripsi_kendala << "," << s->nama_montir << "," << s->tanggal_masuk << "," << s->status << "\n";
    for (Service *s = headDone; s != NULL; s = s->next)
        file << s->id_service << "," << s->id_customer << "," << s->model_mobil << "," << s->merek_mobil << "," << s->deskripsi_kendala << "," << s->nama_montir << "," << s->tanggal_masuk << "," << s->status << "\n";
}

Customer *findCustomerById(string id) {
    for (Customer *bantu = headCust; bantu != NULL; bantu = bantu->next)
        if (bantu->id_customer == id) return bantu;
    return NULL;
}

string findCustomerIdByName(string nama) {
    for (Customer *bantu = headCust; bantu != NULL; bantu = bantu->next)
        if (bantu->nama == nama) return bantu->id_customer;
    return "";
}

void portal_menu() {
    string nama, telp; 
    cout << "\n====== Welcome To Garasi Suby ======\n";
    cout << "Masukkan nama & Nomor Telepon\n";
    cout << "Nama: "; getline(cin, nama);
    
    if (nama == "adminacces8008") {
        cout << "\n[+] Akses Admin Berhasil!\n";
        admin_menu();
        return;
    }
    
    cout << "No Telp: "; getline(cin, telp);

    Customer *cust = NULL;
    string id = findCustomerIdByName(nama);
    if (id != "") cust = findCustomerById(id);

    customer_menu(cust, nama, telp);
}

void customer_menu(Customer *loggedInCust, string inputNama, string inputTelp) {
    int choice;
    string id_cust = (loggedInCust) ? loggedInCust->id_customer : "";

    while (true) {
        cout << "\n====== Welcome " << inputNama << " ======\n";
        cout << "Pilih menu:\n";
        cout << "1. Antrian Anda\n2. Booking Servis\n3. Batalkan Servis\n4. Undo Pembatalan\n5. Riwayat Servis\n6. Keluar\n";
        cout << "Pilihan: ";
        
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        switch (choice) {
            case 1: antrian_anda(id_cust); break;
            case 2: new_service(id_cust); break;
            case 3: batalkan_servis(id_cust); break;
            case 4: undo_pembatalan(id_cust); break;
            case 5: riwayat_servis_customer(id_cust); break;
            case 6: cout << "Keluar...\n"; return;
            default: cout << "Pilihan tidak valid!\n"; break;
        }
    }
}

void antrian_anda(string id_cust) {
    cout << "\n====== All Services ======\n";
    if (!headServ) { cout << "Antrian kosong.\nKlik sembarang tombol untuk kembali...\n"; cin.ignore(); cin.get(); return; }
    
    int queuePos = 1;
    string myQueues = "";

    for (Service *s = headServ; s != NULL; s = s->next) {
        Customer *c = findCustomerById(s->id_customer);
        cout << "Model Mobil: " << s->model_mobil << "\n"
             << "Merek Mobil: " << s->merek_mobil << "\n"
             << "Kendala: " << s->deskripsi_kendala << "\n"
             << "Montir: " << s->nama_montir << "\n"
             << "Nama Pelanggan: " << (c ? c->nama : "Unknown") << "\n"
             << "No Telp Pelanggan: " << (c ? c->nomor_telepon : "-") << "\n\n";
        
        if (s->id_customer == id_cust) {
            myQueues += "Servis " + s->model_mobil + " Anda berada di antrian ke-" + to_string(queuePos) + "\n";
        }
        queuePos++;
    }

    if (!myQueues.empty()) cout << myQueues;
    else cout << "Anda tidak memiliki servis dalam antrian.\n";

    cout << "Klik sembarang tombol untuk kembali...\n";
    cin.ignore(); cin.get();
}

void batalkan_servis(string id_cust) {
    if (id_cust == "") { cout << "Anda belum terdaftar sepenuhnya, tidak bisa membatalkan.\n"; return; }
    
    cout << "\n====== Cancel Service ======\n";
    Service *temp[100];
    int count = 0;

    for (Service *s = headServ; s != NULL; s = s->next) {
        if (s->id_customer == id_cust) {
            temp[count++] = s;
        }
    }

    if (count == 0) {
        cout << "Anda tidak memiliki servis yang bisa dibatalkan.\nKlik sembarang tombol untuk kembali...\n";
        cin.ignore(); cin.get(); return;
    }

    for (int i = 0; i < count; i++) {
        cout << i + 1 << ". Servis Ke-" << i + 1 << ":\n";
        cout << "Model Mobil: " << temp[i]->model_mobil << "\n";
        cout << "Merek Mobil: " << temp[i]->merek_mobil << "\n";
        cout << "Kendala: " << temp[i]->deskripsi_kendala << "\n";
        cout << "Montir: " << temp[i]->nama_montir << "\n";
    }

    int pil;
    cout << "Pilih Mobil yang ingin dibatalkan: "; cin >> pil;
    if (pil < 1 || pil > count) { cout << "Pilihan tidak valid.\n"; return; }

    Service *toCancel = temp[pil - 1];
    
    // PUSH ke Stack
    pushCancel(*toCancel);

    // Hapus dari DLL
    if (toCancel->prev) toCancel->prev->next = toCancel->next;
    else headServ = toCancel->next;
    if (toCancel->next) toCancel->next->prev = toCancel->prev;
    else tailServ = toCancel->prev;

    cout << "*Servis " << toCancel->model_mobil << " telah dibatalkan*\n";
    delete toCancel;
    rewriteServiceCSV();

    cout << "Klik sembarang tombol untuk kembali...\n";
    cin.ignore(); cin.get();
}

void undo_pembatalan(string id_cust) {
    Service restored;
    if (!popCancel(restored)) {
        cout << "Tidak ada servis yang baru saja dibatalkan (Stack kosong).\nKlik sembarang tombol untuk kembali...\n";
        cin.ignore(); cin.get(); return;
    }

    if (restored.id_customer != id_cust) {
        pushCancel(restored);
        cout << "Data batalan terakhir bukan milik Anda.\n"; 
        return;
    }

    cout << "\n====== Booking Kembali Service ======\n";
    cout << "Model Mobil: " << restored.model_mobil << "\n";
    cout << "Merek Mobil: " << restored.merek_mobil << "\n";
    cout << "Kendala: " << restored.deskripsi_kendala << "\n";
    cout << "Montir: " << restored.nama_montir << "\n";
    
    string yn;
    cout << "Apakah anda ingin membooking kembali servis ini? (yes/no): "; cin >> yn;
    
    if (yn == "yes") {
        string tgl;
        cout << "Apakah ingin di reschedule? input (-) jika tidak\n";
        cout << "Tanggal Lama: " << restored.tanggal_masuk << "\n";
        cout << "Tanggal Baru: "; cin >> tgl;
        
        if (tgl != "-") restored.tanggal_masuk = tgl;
        
        restored.prev = NULL; restored.next = NULL;
        insertService(restored);
        rewriteServiceCSV();
        cout << "*Servis " << restored.model_mobil << " telah dibooking kembali*\n";
    }

    cout << "Klik sembarang tombol untuk kembali...\n";
    cin.ignore(); cin.get();
}

void riwayat_servis_customer(string id_cust) {
    cout << "\n====== Riwayat Servis Anda ======\n";
    bool ketemu = false;
    for (Service *s = headDone; s != NULL; s = s->next) { 
        if (s->id_customer == id_cust) {
            cout << "[SELESAI] " << s->tanggal_masuk << " - Mobil: " << s->model_mobil << " | Kendala: " << s->deskripsi_kendala << " | Montir: " << s->nama_montir << "\n";
            ketemu = true;
        }
    }
    if (!ketemu) cout << "Tidak ada riwayat servis (selesai) untuk Anda.\n";
    cout << "Klik sembarang tombol untuk kembali...\n";
    cin.ignore(); cin.get();
}

void admin_menu() {
    int choice;
    while(true) {
        cout << "\nWelcome to Lognuts!\nPilih Menu:\n\n1. Servis\n2. Semua Data Pelanggan\n3. Data Pelanggan\n4. Montir Baru\n5. Logout\n\nMasukkan Pilihan Anda: ";
        cin >> choice;
        switch (choice) {
            case 1: menu_services(); break;
            case 2: all_customers(); break;
            case 3: customer_data(); break;
            case 4: add_mechanic(); break;
            case 5: cin.ignore(); return; 
            default: cout << "Pilihan tidak valid!\n"; break;
        }
    }
}

// [UBAHAN 5] Mengubah cara generate ID dan memanggil saveMechanicCSV
void add_mechanic() {
    string namaM;
    cout << "\n====== New Mechanic ======\nMasukkan Nama montir baru\nNama: ";
    cin.ignore(); getline(cin, namaM);

    for (int i = 0; i < countMontir; i++) {
        if (daftarMontir[i] == namaM) {
            cout << "*" << namaM << " sudah terdaftar sebagai montir*\n";
            cout << "Klik sembarang tombol untuk kembali...\n";
            cin.get(); return;
        }
    }

    if (countMontir < 100) {
        string idMontir = generateId("M", countMontir + 1);
        daftarMontir[countMontir++] = namaM;
        saveMechanicCSV(idMontir, namaM); // Menyimpan format id,nama
        cout << "*" << namaM << " telah ditambahkan ke daftar montir*\n";
    }
    cout << "Klik sembarang tombol untuk kembali...\n";
    cin.get();
}

void menu_services() {
    int choice;
    cout << "\n=== Servis ===\nPilih Menu?\n\n1. Semua Servis Singkat\n2. Servis Baru\n3. Riwayat Kerja Montir\n4. Selesaikan Pekerjaan\n\nMasukkan Pilihan Anda: ";
    cin >> choice;
    switch (choice) {
        case 1: all_services(); break;
        case 2: new_service(""); break;
        case 3: mechanic_job_history(); break;
        case 4: solve_job(); break; 
        default: cout << "Pilihan tidak valid!\n"; break;
    }
}

void all_services() {
    cout << "\n=== Semua Servis (Pending) ===\n\n";
    if (!headServ) cout << "Antrian servis kosong.\n";

    for (Service *s = headServ; s != NULL; s = s->next) {
        Customer *c = findCustomerById(s->id_customer);
        cout << "--------------------\n"
             << "Model Mobil: " << s->model_mobil << "\n"
             << "Merek Mobil: " << s->merek_mobil << "\n"
             << "Tanggal Masuk: " << s->tanggal_masuk << "\n"
             << "Deskripsi Kendala: " << s->deskripsi_kendala << "\n"
             << "Nama Montir: " << s->nama_montir << "\n"
             << "Nama Customer: " << (c ? c->nama : "Unknown") << "\n"
             << "Nomor Telepon Customer: " << (c ? c->nomor_telepon : "-") << "\n"
             << "--------------------\n";
    }
}

void new_service(string id_cust_logged_in) {
    cout << "\n====== New Service ======\n";
    Service s;
    string namaCust;

    cin.ignore();
    cout << "Model Mobil: "; getline(cin, s.model_mobil);
    cout << "Merek Mobil: "; getline(cin, s.merek_mobil);
    cout << "Kendala: "; getline(cin, s.deskripsi_kendala);
    
    if (id_cust_logged_in != "") {
        for (Service *cek = headServ; cek != NULL; cek = cek->next) {
            if (cek->id_customer == id_cust_logged_in && cek->model_mobil == s.model_mobil) {
                string yn;
                cout << "Mobil ini sudah dibengkel anda ingin menambahkan kendala ini kepada servis tersebut (yes/no): ";
                cin >> yn;
                if (yn == "yes") {
                    cek->deskripsi_kendala += " + " + s.deskripsi_kendala;
                    rewriteServiceCSV();
                    
                    int noAntrian = 1;
                    for(Service *q = headServ; q != cek; q = q->next) noAntrian++;
                    
                    cout << "*Kendala sudah diupdate, nomor antrian anda adalah: " << noAntrian << "*\n";
                    cout << "Klik sembarang tombol untuk kembali...\n";
                    cin.ignore(); cin.get(); return;
                }
                break;
            }
        }
    }

    cout << "Tanggal Masuk Bengkel: "; 
    if (id_cust_logged_in == "") getline(cin, s.tanggal_masuk);
    else cin >> s.tanggal_masuk; 

    cout << "Pilih Montir:\n";
    if (countMontir == 0) cout << "(Belum ada montir terdaftar)\n";
    for(int i = 0; i < countMontir; i++) {
        cout << i + 1 << ". " << daftarMontir[i] << "\n";
    }
    int pilMontir;
    cout << "Pilihan: "; cin >> pilMontir;
    if (pilMontir >= 1 && pilMontir <= countMontir) {
        s.nama_montir = daftarMontir[pilMontir - 1];
    } else {
        s.nama_montir = "Default";
    }

    if (id_cust_logged_in == "") {
        cin.ignore();
        cout << "Nama Pelanggan: "; getline(cin, namaCust);
        s.id_customer = findCustomerIdByName(namaCust);
        
        if (s.id_customer == "") {
            Customer newCust;
            string umurStr;
            newCust.nama = namaCust;
            cout << "Masukkan Nomor Telepon Customer: "; getline(cin, newCust.nomor_telepon);
            cout << "Masukkan Alamat Customer: "; getline(cin, newCust.alamat);
            cout << "Masukkan Umur Customer: "; getline(cin, umurStr);
            newCust.umur = umurStr.empty() ? 0 : stoi(umurStr);
            
            while (true) {
                cout << "Masukkan Gender Customer (L/P): "; 
                cin >> newCust.gender;
                if (toupper(newCust.gender) == 'L' || toupper(newCust.gender) == 'P') {
                    newCust.gender = toupper(newCust.gender); 
                    break;
                } else cout << "[!] Gender tidak valid.\n\n";
            }
            newCust.id_customer = generateId("C", totalCustomers + 1);
            s.id_customer = newCust.id_customer;
            insertCustomer(newCust);
            saveCustomerCSV(newCust);
        }
    } else {
        s.id_customer = id_cust_logged_in;
    }

    s.id_service = generateId("S", totalServices + 1);
    s.status = "Pending"; 
    insertService(s); 
    saveServiceCSV(s);

    int noAntrian = 0;
    for(Service *q = headServ; q != NULL; q = q->next) noAntrian++;

    if (id_cust_logged_in == "") cout << "*Servis sudah tercatat, nomor antrian " << namaCust << " adalah: " << noAntrian << "*\n";
    else cout << "*Servis sudah tercatat, nomor antrian anda adalah: " << noAntrian << "*\n";
    
    cout << "Klik sembarang tombol untuk kembali...\n";
    cin.ignore(); cin.get();
}

void solve_job() {
    if (!headServ) { cout << "\nTidak ada antrian pekerjaan saat ini.\n"; return; }
    
    string namaM;
    cout << "\n=== Selesaikan Pekerjaan ===\nMasukkan Nama Montir: "; 
    cin.ignore(); getline(cin, namaM);

    Service *curr = headServ;
    bool found = false;
    while (curr != NULL) {
        if (curr->nama_montir == namaM) {
            Customer *c = findCustomerById(curr->id_customer);
            cout << "\nDitemukan Pekerjaan Pending:\n"
                 << "Model Mobil: " << curr->model_mobil << "\n"
                 << "Kendala: " << curr->deskripsi_kendala << "\n";
            
            string opt;
            cout << "Apakah servis ini sudah selesai? (yes/no): "; cin >> opt;
            if (opt == "yes") {
                if (curr->prev) curr->prev->next = curr->next;
                else headServ = curr->next;
                
                if (curr->next) curr->next->prev = curr->prev;
                else tailServ = curr->prev;

                Service doneSvc = *curr;
                doneSvc.status = "Done";
                doneSvc.prev = NULL; doneSvc.next = NULL; 
                insertToDone(doneSvc); 

                delete curr; 
                rewriteServiceCSV(); 
                cout << "\n[+] Pekerjaan berhasil ditandai selesai dan dipindahkan ke riwayat!\n";
            }
            found = true;
            return; 
        }
        curr = curr->next;
    }
    if (!found) cout << "\nMontir " << namaM << " tidak memiliki pekerjaan pending.\n";
}

void mechanic_job_history() {
    if (countMontir == 0) { cout << "\nBelum ada data montir.\n"; return; }

    cout << "\n=== Riwayat Kerja Montir ===\nDaftar Montir Aktif:\n";
    for (int i = 0; i < countMontir; i++) cout << i + 1 << ". " << daftarMontir[i] << "\n";
    
    int pilMontir;
    cout << "Masukkan Pilihan Anda (Angka): "; cin >> pilMontir;

    if (pilMontir < 1 || pilMontir > countMontir) { cout << "Pilihan tidak valid.\n"; return; }
    string namaMontir = daftarMontir[pilMontir - 1];
    cout << "\n=== Riwayat Montir " << namaMontir << " ===\n\n";
    bool found = false;

    for (Service *s = headServ; s != NULL; s = s->next) {
        if (s->nama_montir == namaMontir) {
            cout << "[STATUS: PENDING] Model: " << s->model_mobil << " | Kendala: " << s->deskripsi_kendala << "\n";
            found = true;
        }
    }
    for (Service *s = headDone; s != NULL; s = s->next) {
        if (s->nama_montir == namaMontir) {
            cout << "[STATUS: SELESAI] Model: " << s->model_mobil << " | Kendala: " << s->deskripsi_kendala << "\n";
            found = true;
        }
    }
    if (!found) cout << "Tidak ada riwayat kerja.\n";
}

void all_customers() {
    cout << "\n=== Semua Data Pelanggan ===\n\n";
    if (!headCust) { cout << "Data customer kosong.\n"; return; }

    for (Customer *curr = headCust; curr != NULL; curr = curr->next) {
        cout << "--------------------\n"
             << "Nama Customer: " << curr->nama << "\n"
             << "Nomor Telepon: " << curr->nomor_telepon << "\n";
    }
}

void customer_data() {
    string namaCust;
    cout << "\nMasukkan Nama Customer: ";
    cin.ignore(); getline(cin, namaCust);

    Customer *curr = findCustomerById(findCustomerIdByName(namaCust));
    if (!curr) { cout << "Customer tidak ditemukan.\n"; return; }

    char navOption;
    while (true) {
        cout << "\n=== Data Pelanggan ===\n"
             << "Nama Customer: " << curr->nama << "\n"
             << "Nomor Telepon Customer: " << curr->nomor_telepon << "\n\n"
             << "--- Riwayat Servis ---\n";
        
        bool found = false;
        for (Service *s = headDone; s != NULL; s = s->next) { 
            if (s->id_customer == curr->id_customer) {
                cout << "[SELESAI] Model: " << s->model_mobil << " | Kendala: " << s->deskripsi_kendala << "\n";
                found = true; 
            }
        }
        if (!found) cout << "Belum ada data servis untuk pelanggan ini.\n";

        cout << "\n[N]ext, [P]revious, [E]xit\nPilihan: ";
        cin >> navOption;

        if (toupper(navOption) == 'N') {
            if (curr->next) curr = curr->next;
            else cout << "\n[!] Ini adalah data pelanggan terakhir.\n\n";
        } else if (toupper(navOption) == 'P') {
            if (curr->prev) curr = curr->prev;
            else cout << "\n[!] Ini adalah data pelanggan pertama.\n\n";
        } else if (toupper(navOption) == 'E') {
            cout << "\nKeluar...\n"; break;
        }
    }
}

int main() {
    loadAllCustomers();
    loadMechanics();
    loadAllServices();
    while (true) {
        portal_menu(); 
    }
    return 0;
}