#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <stdarg.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <zlib.h>
#include <stdexcept>
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <vector>
#include <unordered_set>
#include <openssl/sha.h>
#include <filesystem>
#include <unordered_map>
#include <queue>
#include <string.h>
#include <math.h>


using namespace std;
namespace fs = std::filesystem;

#define vs vector<string>
#define PIECE_SIZE 524288
#define BUFFER_SIZE 1024
#define O_BINARY 0


extern string currProjectPath ;


struct IndexEntry {
    string name;
    string sha1;
};

struct TreeEntry {
    string mode;
    string type;
    string sha1;
    string name;
};




struct Commit {
    string treeHash;
    string message;
    string parentHash; // Empty if this is the first commit
    string sha; // Commit SHA
    string timestamp;
    string usrname;
    string usremail;

    Commit(const string& tree, const string& msg, const string& commitHash,const string& parent)
        : treeHash(tree), message(msg), sha(commitHash),parentHash(parent) {
        // Generate timestamp
        auto now = chrono::system_clock::now();
        auto time = chrono::system_clock::to_time_t(now);
        timestamp = ctime(&time);
        usrname = "adarsh sharma";
        usremail = "abcd@efg.com";
        
        // Create commit SHA (for simplicity, you can replace this with an actual hashing function)
        // sha = getContentSha1((tree + message + parent + timestamp).c_str(), 
        //                      (tree + message + parent + timestamp).size());

    }
};


void printInfo(string info);
void printInfoSl(string info);
void printerror(string er);
void printerrorSl(string er);
void displayHelp();
bool checkInit();
vector<string> splitFromDelimiter(const string& ipStr, char delimiter);
bool isRegularFile(const char *path);
bool isDirectory(const string& path);
vector<string> getFilesFromPath(string path);
vector<unsigned char> compressFileToVector(const string& filename, uLongf &originalSize);
vector<unsigned char> compressData(const string& filename, uLongf &originalSize);
vector<unsigned char> decompressDataFromVector(const vector<unsigned char>& compressedData, uLong originalSize);
vector<unsigned char> decompressData(const vector<unsigned char>& compressedData, uLongf originalSize);
long long getFileSize(const char* path);
string getContentSha1(const char* content, size_t bytesRead);
string getPieceSha1(const char* path, string fSize, int chunkNo);
string getFileSha1(const char* path);
string getPermissions(const fs::path& path);
void copyFile(const char *source_path, const char *dest_path);
void getEntries(string currProjectPath, vector<string> &files);
void copyDirectory(const fs::path& source, const fs::path& destination);
void appendToFile(const char *file_path, const char *data);
char* readFileToStr(const char *file_path);
string findFileRecursively(const string directory, const string& targetName);