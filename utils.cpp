#include "headerFiles.h"

/********************************************
 
            UTILS METHOGS STARTS HERE


********************************************/



 
string currProjectPath = "";



 void printInfo(string info) {
    cout << info <<endl;
 }
  
 void printInfoSl(string info) {
    cout << info ;
}

void printerror(string er){
    cerr << er << endl;
}

void printerrorSl(string er){
    cerr << er;
}

void displayHelp() {
    printInfo("Available commands:\n");
    printInfo("  init        Initialize a new repository");
    printInfo("  hash-object [-w] <file>     Compute the object ID and optionally write it");
    printInfo("  cat-file <flag> <file_sha>  Display information about a Git object");
    printInfo("  write-tree           Create a tree object from the current directory");
    printInfo("  ls-tree <sha1_hash> [--name-only]    List the contents of a tree object");
    printInfo("  add .   Adds files or directories to the staging area");
    printInfo("  commit [-m] <Commit message>    Creates a commit object, representing a snapshot of the staged changes");
    printInfo("  log  Displays the commit history from the latest commit to the oldest");
    printInfo("  checkout <commit_sha>  restoring the state of the project as it was at that commit");
}

bool checkInit() {
    char buffer[PATH_MAX];
    getcwd(buffer, sizeof(buffer));
    string current_path(buffer);

    string path = ".mygit";
    cout << path << endl;
     try {
        return filesystem::exists(path) && filesystem::is_directory(path);
    } catch (const filesystem::filesystem_error& e) {
        cerr << "Filesystem error: " << e.what() << endl;
        return false; // Return false if an error occurs
    }
}

vector<string> splitFromDelimiter(const string& ipStr, char delimiter) {
    vector<string> result;
    size_t start = 0;  // Starting index of the current substring

    // Looping through the entire string
    for (size_t end = 0; end < ipStr.length(); ++end) {
        // When the delimiter is found, extract the substring
        if (ipStr[end] == delimiter) {
            result.push_back(ipStr.substr(start, end - start)); // Extracting from delimitter and add to result
            start = end + 1; // Move the start index to the next character after the delimiter
        }
    }

    // Adding the last substring (or the only one if there were no delimiters)
    result.push_back(ipStr.substr(start));

    return result;  
}

bool isRegularFile(const char *path) {
    struct stat path_stat;
    stat(path, &path_stat);
    return S_ISREG(path_stat.st_mode);
}

bool isDirectory(const string& path) {
     try {
        return filesystem::exists(path) && filesystem::is_directory(path);
    } catch (const filesystem::filesystem_error& e) {
        cerr << "Filesystem error: " << e.what() << endl;
        return false; // Return false if an error occurs
    }
}

vector<string> getFilesFromPath(string path) {
    vector<string> toret;
    struct dirent *entry;
    DIR *dir = opendir(path.c_str());
    if (dir == NULL) {
        cout << "Error in opening Directory";
        exit(EXIT_FAILURE);
    }
    while ((entry = readdir(dir)) != NULL) {
        //cout << entry->d_name << endl;
        string fname = entry->d_name;
        string filepath = path + "/" + fname;
        if (isRegularFile(filepath.c_str()))
        {
            if (fname == "." || fname == ".." || fname == ".mygit" || fname == "a.out" || fname == ".vscode" || fname == "mygit") {
                continue;
            }
            else {
                toret.push_back(fname);
            }
        }
    }
    closedir(dir);
    return toret;
}


vector<unsigned char> compressFileToVector(const string& filename, uLongf &originalSize) {
    ifstream file(filename, ios::binary);
    if (!file) {
        throw runtime_error("Could not open file for reading");
    }

    const size_t bufferSize = 1024 * 1024; // 1 MB buffer
    vector<unsigned char> buffer(bufferSize);
    vector<unsigned char> compressedData;

    while (file.read(reinterpret_cast<char*>(buffer.data()), buffer.size()) || file.gcount() > 0) {
        size_t bytesRead = file.gcount();
        originalSize +=bytesRead;
        uLongf compressedSize = compressBound(bytesRead);
        vector<unsigned char> tempCompressedData(compressedSize);
        
        if (compress(tempCompressedData.data(), &compressedSize, buffer.data(), bytesRead) != Z_OK) {
            throw runtime_error("Compression failed");
        }

        tempCompressedData.resize(compressedSize);
        compressedData.insert(compressedData.end(), tempCompressedData.begin(), tempCompressedData.end());
    }

    file.close();
    return compressedData;
}


vector<unsigned char> compressData(const string& filename, uLongf &originalSize) {
    ifstream file(filename, ios::binary);
    if (!file) {
        throw runtime_error("Could not open file for reading");
    }

    const size_t bufferSize = 1024 * 1024; // 1 MB buffer
    vector<unsigned char> buffer(bufferSize);
    vector<unsigned char> compressedData;

    while (file.read(reinterpret_cast<char*>(buffer.data()), buffer.size()) || file.gcount() > 0) {
        size_t bytesRead = file.gcount();
        originalSize +=bytesRead;
        uLongf compressedSize = compressBound(bytesRead);
        vector<unsigned char> tempCompressedData(compressedSize);
        
        if (compress(tempCompressedData.data(), &compressedSize, buffer.data(), bytesRead) != Z_OK) {
            throw runtime_error("Compression failed");
        }

        tempCompressedData.resize(compressedSize);
        compressedData.insert(compressedData.end(), tempCompressedData.begin(), tempCompressedData.end());
    }

    file.close();
    return compressedData;

}


vector<unsigned char> decompressDataFromVector(const vector<unsigned char>& compressedData, uLong originalSize) {
    if(originalSize <= 0) return {};
    vector<unsigned char> decompressedData(originalSize);
    if (uncompress(decompressedData.data(), &originalSize, compressedData.data(), compressedData.size()) != Z_OK) {
        throw runtime_error("Decompression failed");
    }

    return decompressedData;
}

vector<unsigned char> decompressData(const vector<unsigned char>& compressedData, uLongf originalSize) {
   if(originalSize <= 0) return {};
   vector<unsigned char> decompressedData(originalSize);
    if (uncompress(decompressedData.data(), &originalSize, compressedData.data(), compressedData.size()) != Z_OK) {
        throw runtime_error("Decompression failed");
    }

    return decompressedData;
}


long long getFileSize(const char* path){
    
    FILE *fd = fopen(path, "rb"); 

    long size=-1;
    if(fd){
        fseek (fd, 0, SEEK_END);
        size = ftell(fd)+1;
        fclose(fd);
    }
    else{
        printf("unable to find file\n");
        return -1;
    }
    return size;
}

string getContentSha1(const char* content, size_t bytesRead) {
    char buffer[bytesRead+1] ;
    strcpy(buffer, content);
    unsigned char sha1buff[SHA_DIGEST_LENGTH];
    if (!SHA1(reinterpret_cast<const unsigned char*>(buffer), bytesRead, sha1buff)) {
        printerror("Error: Failed while calculating SHA-1");
        return "";
    }

    // Convert SHA-1 to hexadecimal string
    string sha1;
    for (int i = 0; i < SHA_DIGEST_LENGTH; i++) {
        char chbuffer[3];
        sprintf(chbuffer, "%02x", sha1buff[i]);
        sha1 += string(chbuffer);
    }

    // cout << "Content Piece SHA-1 --> " << sha1 << endl; //test

    return sha1;
}

string getPieceSha1(const char* path, string fSize, int chunkNo) {
    string inputPath = string(path);
    long fileSize = stol(fSize);

    // if (inputPath.compare(0, 2, "./") == 0) {
    //     inputPath = inputPath.substr(2); // Remove "./"
    // }
    // else if (inputPath.compare(0, 1, "/") == 0) {
    //     inputPath = inputPath.substr(1); // Remove "/"
    // }
    // path = inputPath.c_str();
    
    // Open the file
    int startOffset = chunkNo*PIECE_SIZE;
    int fd = open(path, O_RDONLY);
    if (fd == -1) {
        printerror("Error: Unable to open the file: " + string(path));
        return "";
    }

    // Seek to the specified offset
    if (lseek(fd, startOffset, SEEK_SET) == -1) {
        printerror("Error: Unable to seek to offset in file.");
        close(fd);
        return "";
    }

    // Read up to 512 Kbytes
    char buffer[PIECE_SIZE];
    ssize_t bytesRead = read(fd, buffer, sizeof(buffer));
    if (bytesRead < 0) {
        printerror("Error: Problem has occurred while reading from the file.");
        close(fd);
        return "";
    }

    // Check if file is empty
    if (bytesRead == 0) {
        // printerror("Warning: File is empty or not having any data.");
    }

    // Calculate SHA-1
    unsigned char sha1buff[SHA_DIGEST_LENGTH];
    if (!SHA1(reinterpret_cast<const unsigned char*>(buffer), bytesRead, sha1buff)) {
        printerror("Error: failed while calculating SHA-1");
        close(fd);
        return "";
    }

    // Convert SHA-1 to hexadecimal string
    string sha1;
    for (int i = 0; i < SHA_DIGEST_LENGTH; i++) {
        char chbuffer[3];
        sprintf(chbuffer, "%02x", sha1buff[i]);
        sha1 += string(chbuffer);
    }

    // cout << "Piece SHA-1 --> " << sha1 << endl; //test

    // Close the file descriptor
    close(fd);
    return sha1;
}

string getFileSha1(const char* path) {
   long fsize= getFileSize(path);
   if(fsize == -1) return "";
   int pieces = ceil((fsize)/(float)PIECE_SIZE); //524288.0);
    string piecewiseHash = "";
    for(int i = 0; i < pieces; i++) {
        piecewiseHash += getPieceSha1(path, to_string(fsize), i);
    }

    string sha1;
    unsigned char sha1buff[SHA256_DIGEST_LENGTH];
    if(!SHA256(reinterpret_cast<const unsigned char *>(&piecewiseHash[0]), piecewiseHash.length(), sha1buff)){
        printerror("Error: Failed while calculating sha1 for Complete File");
    }
    else{
        for(int i=0; i<SHA256_DIGEST_LENGTH; i++){
            char chbuffer[3];
            sprintf(chbuffer, "%02x", sha1buff[i]&0xff);
            sha1 += string(chbuffer);
        }
    }
    // cout << "Sha-1 --> " << sha1 << endl; //test
    return sha1;
}



string getPermissions(const fs::path& path) {
    struct stat statbuf;

    if (stat(path.c_str(), &statbuf) != 0) {
        throw runtime_error("Failed to get file status");
    }

    // Determine the file type and permissions
    string permissions;

    if (S_ISDIR(statbuf.st_mode)) {
        permissions = "040000";  // Directory
    } else {
        permissions = "100644";  // Regular file (default)
    }

    // Modify permissions based on actual permissions
    // Owner permissions
    permissions[2] = (statbuf.st_mode & S_IRUSR) ? '4' : '0'; // Read
    permissions[3] = (statbuf.st_mode & S_IWUSR) ? '2' : '0'; // Write
    permissions[4] = (statbuf.st_mode & S_IXUSR) ? '1' : '0'; // Execute

    // Group permissions
    permissions[5] = (statbuf.st_mode & S_IRGRP) ? '4' : '0'; // Read
    permissions[6] = (statbuf.st_mode & S_IWGRP) ? '2' : '0'; // Write
    permissions[7] = (statbuf.st_mode & S_IXGRP) ? '1' : '0'; // Execute

    // Other permissions
    permissions[8] = (statbuf.st_mode & S_IROTH) ? '4' : '0'; // Read
    permissions[9] = (statbuf.st_mode & S_IWOTH) ? '2' : '0'; // Write
    permissions[10] = (statbuf.st_mode & S_IXOTH) ? '1' : '0'; // Execute

    return permissions;
}

void copyFile(const char *source_path, const char *dest_path) {
    FILE *source_file = fopen(source_path, "rb");
    FILE *dest_file = fopen(dest_path, "wb");
    
    if (source_file && dest_file) {
        char buffer[BUFFER_SIZE];
        size_t bytes_read;
        
        while ((bytes_read = fread(buffer, 1, sizeof(buffer), source_file)) > 0) {
            fwrite(buffer, 1, bytes_read, dest_file);
        }
        
        fclose(source_file);
        fclose(dest_file);
        // printf("File copied from %s to %s\n", source_path, dest_path);
    } else {
        if (source_file) fclose(source_file);
        perror(source_file ? "Error opening destination file" : "Error opening source file");
    }
}

void getEntries(string currProjectPath, vector<string> &files) {
    try {
        for (const auto& entry : filesystem::directory_iterator(currProjectPath)) {
            if(entry.is_directory() && entry.path().filename() != ".mygit") 
                getEntries(entry.path(), files);
            if (!entry.is_directory() && entry.path().filename() != ".mygit") {
                files.push_back(entry.path().string());
            }
        }
    }
    catch (const filesystem::filesystem_error& e) {
        cerr << "Filesystem error: " << e.what() << endl;
        return; 
    }
}



void copyDirectory(const fs::path& source, const fs::path& destination) {
    try {
        // Check if source directory exists
        if (!fs::exists(source) || !fs::is_directory(source)) {
            cerr << "Source directory does not exist or is not a directory.\n";
            return;
        }

        // Create destination directory
        fs::create_directories(destination);

        // Iterate through the source directory
        for (const auto& entry : fs::directory_iterator(source)) {
            const auto& path = entry.path();
            auto destPath = destination / path.filename();

            // If the entry is a directory, recursively copy it
            if (fs::is_directory(path)) {
                copyDirectory(path, destPath);
            } else {
                // If it's a file, copy the file
                fs::copy(path, destPath, fs::copy_options::overwrite_existing);
            }
        }

        // cout << "Directory copied successfully from " << source << " to " << destination << ".\n";
    } catch (const fs::filesystem_error& e) {
        cerr << "Error: " << e.what() << '\n';
    }
}

void appendToFile(const char *file_path, const char *data) {
    // Open the file in append mode
    FILE *file = fopen(file_path, "a");
    if (!file) {
        perror("Error: failed opening file");
        return;
    }

    // Write data to the file
    fprintf(file, "%s\n", data);

    // Close the file
    fclose(file);
    // printf("Data appended to %s\n", file_path);
}


char* readFileToStr(const char *file_path) {
    FILE *file = fopen(file_path, "r");
    if (!file) {
        perror("No Logs in file");
        return NULL;
    }

    // Move the file pointer to the end to determine the file size
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET); // Reset file pointer to the beginning

    // Allocate memory for the content (+1 for null terminator)
    char *content = (char *)malloc(file_size + 1);
    if (!content) {
        perror("Memory allocation error");
        fclose(file);
        return NULL;
    }

    // Read the file content into the allocated memory
    fread(content, 1, file_size, file);
    content[file_size] = '\0'; // Null-terminate the string

    fclose(file);
    return content;
}

string findFileRecursively(const string directory, const string& targetName) {
    try {
        for (const auto& entry : filesystem::recursive_directory_iterator(directory)) {
             if (entry.is_directory() && entry.path().filename() == targetName && (isRegularFile((entry.path().string() + '/' + entry.path().filename().string()).c_str()))) {
                return entry.path().string() ;
            }
            if (entry.is_regular_file() && entry.path().filename() == targetName) {
                return entry.path().string() ;
            }
        }
    } catch (const filesystem::filesystem_error& e) {
        cerr << "Filesystem error: " << e.what() << endl;
        return ""; 
    }
    return "";
}





/********************************************
 
        UTILS METHOGS ENDS HERE


********************************************/