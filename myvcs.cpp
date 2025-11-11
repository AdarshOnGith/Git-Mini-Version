#include "headerFiles.h"


int init() {
    char buffer[PATH_MAX];
    getcwd(buffer, sizeof(buffer));
    string current_path(buffer);
    currProjectPath = current_path;
    if(isDirectory(".mygit")) {
        printInfo("Already Initialized .mygit");
        return -1;
    }
    if (mkdir(".mygit", 0777) == -1) {
        cerr << "Error: failed to create .mygit for init() " << strerror(errno) << endl;
        return 0;
    } else {

        if (chdir(".mygit") == -1) {
            cerr << "Error: Failed to Move to .mygit for init() " << strerror(errno) << endl;
            return 0;
        } else {
            if (mkdir("commit", 0777) == -1) {
                cerr << "Error: failed to create commit directory for init()  " << strerror(errno) << endl;
                return 0;
            }
             if (mkdir("objects", 0777) == -1) {
                cerr << "Error: failed to create objects directory for init()  " << strerror(errno) << endl;
                return 0;
            }
            string headFilePath = "HEAD";
            ofstream headFile(headFilePath, ios::binary | ios::app ); // trunc to overwrite if it exists
                if (!headFile) {
                    cerr << "Error creating HEAD file." << endl;
                    return 0;
                }
            headFile.close();


            string logFilePath = "logs";
            ofstream logFile(logFilePath, ios::binary | ios::app ); // trunc to overwrite if it exists
                if (!logFile) {
                    cerr << "Error creating log file." << endl;
                    return 0;
                }
            logFile.close();
        }

    }

    return 1;
};


bool writeBlob(const string& fileName, const string& fileHashCode, string targetPath) {
    

    ifstream file(fileName, ios::binary);
    // Check if the file opened successfully
    if (!file.is_open()) {
        cerr << "Error: Unable to open file " << fileName << endl;
        return false;
    }

    // Read the content of the file
    // string content((istreambuf_iterator<char>(file)),
    //                     istreambuf_iterator<char>());
    // file.close(); // Close the file after reading


    // auto compressedData = compressData(content);



    uLongf originalSize = 0;
    vector<unsigned char>  compData= compressFileToVector(fileName, originalSize);

    // Create the directory if it doesn't exist
    fs::create_directories(targetPath);

    // Store the blob in .mygit/objects
    ofstream blobFile((targetPath + fileHashCode), ios::binary);
    
    // Check if the blob file opened successfully
    if (!blobFile.is_open()) {
        cerr << "Error: Unable to create blob file " << fileHashCode << endl;
        return false;
    }
    blobFile << "blob " << originalSize << " $"  ;
    blobFile.write(reinterpret_cast<const char*>(compData.data()), compData.size());
    

    // uLongf originalSize = content.size();
     
    // blobFile << "blob " << originalSize << " $"  ;

    // // Write compressed data
    // blobFile.write(reinterpret_cast<const char*>(compressedData.data()), compressedData.size());

    // blobFile << "$";

    // cout<< string(reinterpret_cast<const char*>(compressedData.data())) <<  " | " << compressedData.size() << endl;


/*
    content = "blob " + to_string(content.size()) + '\0'  + '\n' + string(reinterpret_cast<const char*>(compressedData.data()));

    cout << content << endl;
    // Write the content to the blob file
    // blobFile.write(reinterpret_cast<const char*>(compressedData.data()), compressedData.size());
    blobFile.write(content.c_str(), content.size());
*/
    // Check for write errors
    if (!blobFile) {
        cerr << "Error: Failed to write to blob file " << fileHashCode << endl;
        return false;
    }

    blobFile.close(); // Close the blob file
    // printInfo("Blob Written Successfully!"); // + (" | " + fileName + " | " + targetPath + " | " + fileHashCode)));
    return true;
}

void hashObj(string fileName,bool blobWrt) {
        
    char buffer[PATH_MAX];
    getcwd(buffer, sizeof(buffer));
    string current_path(buffer);

    string filePath = current_path + '/' + fileName;
    if(!isRegularFile(filePath.c_str())) {
        if(isDirectory(filePath))
            cout << "Directory Hash: " << (getFileSha1(filePath.c_str())) << endl; //  get  hash 
        else
            cerr<< "Error: Either File is corrupt or a special file or not a file/directory."<< endl;
        exit(EXIT_FAILURE);
    }
    string fileHashCode = getFileSha1(filePath.c_str());

    if(blobWrt) {
        if (!writeBlob(fileName, fileHashCode, ".mygit/objects/")) {
            cerr << "Error: Failed to write the blob." << endl;
            return;
        }
    }

    printInfo("File Hash: " + fileHashCode);
    
    return;
}

void getDecompressedContent(const string& objectPath) {
   ifstream objFile(objectPath, ios::binary);
    if (!objFile) {
        throw runtime_error("Could not open compressed data file");
    }

    vector<unsigned char> compressedDataraw((istreambuf_iterator<char>(objFile)), {});
    objFile.close();

    uLongf originalsz = 22685; 
    string header = "";
    long long i = 0;
    for(i = 0; i < compressedDataraw.size() ; i++) {
        if(compressedDataraw[i] == '$') {
            i++;
            break;
        }
        header += compressedDataraw[i];
    }
    originalsz = stoll(splitFromDelimiter(header, ' ')[1]);
    vector<unsigned char> compressedData(compressedDataraw.begin()+i, compressedDataraw.end());
    try {
        // Decompress the data
        vector<unsigned char> decompressedData = decompressData(compressedData, originalsz);
        if(decompressedData.size() > 0) {
            for(auto i : decompressedData)
                cout<< i;

            cout<<endl;
        }
    } catch (const runtime_error& e) {
        cerr << "Decompression error: " << e.what() << endl;
        cerr << "Compressed size: " << compressedData.size() << endl;
        cerr << "Expected original size: " << originalsz << endl;
    }
}


void writeDecompressedContent(const string& objectPath, const string& targetPath) {
    
    ifstream objFile(objectPath, ios::binary);
    if (!objFile) {
        throw runtime_error("Could not open compressed data file");
    }

    vector<unsigned char> compressedDataraw((istreambuf_iterator<char>(objFile)), {});
    objFile.close();

    long long originalsz = 22685;
    string header = "";
    long long i = 0;
    for(i = 0; i < compressedDataraw.size() ; i++) {
        if(compressedDataraw[i] == '$') {
            i++;
            break;
        }
        header += compressedDataraw[i];
    }
    originalsz = stoll(splitFromDelimiter(header, ' ')[1]);
    vector<unsigned char> compressedData(compressedDataraw.begin()+i, compressedDataraw.end());
    try {
        // Decompress the data
        vector<unsigned char> decompressedData = decompressData(compressedData, originalsz);
        // for(auto i : decompressedData)
        //     cout<< i;

        // cout<<endl;

        fs::path filePath(targetPath);
        fs::path parentDir = filePath.parent_path();

        if (!parentDir.empty() && !fs::exists(parentDir)) {
            fs::create_directories(parentDir); // Create the directory structure
        }
        ofstream outputFile(targetPath, ios::out | ios::trunc); // 

        if (!outputFile) {
            cerr << "Error creating or opening file: " << targetPath << endl;
            return;
        }
        if(decompressedData.size() > 0)
            outputFile.write(reinterpret_cast<const char*>(decompressedData.data()), decompressedData.size());
        
        fs::permissions(targetPath, fs::perms::owner_all | fs::perms::group_read | fs::perms::group_exec | fs::perms::others_read | fs::perms::others_exec); //755
        outputFile.close();

    } catch (const runtime_error& e) {
        cerr << "Decompression error: " << e.what() << endl;
        cerr << "Compressed size: " << compressedData.size() << endl;
        cerr << "Expected original size: " << originalsz << endl;
    }
}


void writeTreeCompressHelper(string targetPath, string metaDataStr) {
    // string filePath = current_path + '/' + fileName;
    

    vector<string> metaData = splitFromDelimiter(metaDataStr, '\n');
    metaData.pop_back();
    long long loop = metaData.size();
    for(int i = 0; i < loop; i++) {
        vector<string> tmp = splitFromDelimiter(metaData[i], ' ');
        string fileHashCode = tmp[0]; //getFileSha1(filePath.c_str());
        string filePath = tmp[2];
        string fileName =  tmp[1];
        if(!isRegularFile(filePath.c_str())) {
            cerr<< "Error: File maybe corrupted or speacial file or not a file. "<< endl;
            exit(EXIT_FAILURE);
        }
        if (!writeBlob(filePath, fileHashCode, targetPath + '/')) {
            cerr << "Failed to write the blob." << endl;
        }

    }
    
    return;
}


vector<string> captureDirectoryStructure(const string& currPath, queue<pair<string,pair<string, string>>>  &dirsName, string &totSize) {
    string treeData;
    string compressHelper;
    uintmax_t totalSize = 0;
    for (const auto& entry : filesystem::directory_iterator(currPath)) {
        string type = entry.is_directory() ? "tree" : "blob";
        string name = entry.path().filename().string();
        if(name == ".mygit") continue;
        // string path = currPath + '/' + name;
        string objectHash = getFileSha1(entry.path().c_str()); //  get  hash 

        // Assuming a permission representation (e.g., "100644" for regular files)
        string permissions = getPermissions(entry.path()); // permissions
        
        // Construct the line with permissions, type, hash, and name
        treeData += permissions + " " + type + " " + objectHash + " " + name + "\n";

        if(type == "tree") dirsName.push({name,{(currPath + '/' + name) , objectHash}});
        else {
            compressHelper += objectHash + " " + name + " " + entry.path().string() + "\n";
        }

        if (fs::is_regular_file(entry)) {
                totalSize += fs::file_size(entry);
        }  // else totalSize += entry.file_size();
    }

    totSize = to_string(totalSize);

    return {treeData, compressHelper};
}


string createTreeObject(const string& treeData , string pathToStore, bool calHash, string hashCode, string totSize) {
    string objectContent = "tree " + totSize + '\n' + treeData;
    string sha1Hash;
    if(calHash)
        sha1Hash = getContentSha1(objectContent.c_str(), objectContent.size());
    else sha1Hash = hashCode;
    // Store the object in .mygit/objects
    string dirPath = pathToStore + '/';
    
    if(calHash)
        dirPath = pathToStore + sha1Hash + '/';

    filesystem::create_directory(dirPath);

    ofstream blobFile(dirPath + sha1Hash, ios::binary);
    if (blobFile) {
        blobFile.write(objectContent.c_str(), objectContent.size());
        blobFile.close();
    }
    return sha1Hash;
}

string getDifferencePath(const string& path1, const string& path2) {
    // Assuming path1 is a prefix of path2
    if (path2.find(path1) == 0) { // Check if path2 starts with path1
        return path2.substr(path1.length()); // Get the differing part
    }
    return ""; // Return empty if path1 is not a prefix of path2
}

uintmax_t getSubDirSize(const string& currPath, queue<pair<string,pair<string, string>>>  dirsName) {
    currProjectPath += "/";
    uintmax_t totaldirSize = 0;
    while(!dirsName.empty()) {
        auto dirsData = dirsName.front();
        dirsName.pop();
        string dirName = dirsData.first;
        string newPath = dirsData.second.first;
        string dirHash = dirsData.second.second;
        string totSize = "";
        string treeData = captureDirectoryStructure(newPath,dirsName, totSize)[0];
        // string treePath = basePath;
        totaldirSize += stoull(totSize);
        // treePath += getDifferencePath(currProjectPath, newPath);
    }
    return totaldirSize;
}

void checkAndHandleSubDirs(const string& currPath, string basePath,  queue<pair<string,pair<string, string>>>  &dirsName) {
    currProjectPath += "/";

    while(!dirsName.empty()) {
        auto dirsData = dirsName.front();
        dirsName.pop();
        string dirName = dirsData.first;
        string newPath = dirsData.second.first;
        string dirHash = dirsData.second.second;
        string totSize = "";
        vector<string> tmpData = captureDirectoryStructure(newPath, dirsName, totSize);
        string treeData = tmpData[0];
        // string treeData = captureDirectoryStructure(newPath,dirsName, totSize);
        string treePath = basePath;
        treePath += getDifferencePath(currProjectPath, newPath) + '/';

        string treeHash = createTreeObject(treeData, treePath, false, dirHash, totSize);
       writeTreeCompressHelper(treePath , tmpData[1]);
    }
}

int trySubTree(const string& basePath, const string& objName, string &objectPath) {
    try {
        // Iterate over the directory and its subdirectories
        for (const auto& entry : fs::recursive_directory_iterator(basePath)) {
            if (entry.path().filename() == objName) {
                objectPath = entry.path();
                return 1; // Return 1 if found
            }
        }
    } catch (const fs::filesystem_error& e) {
        cerr << "Error: " << e.what() << endl;
        return 0; // Return 0 on error
    }

    return 0; // Return 0 if not found
}


vector<TreeEntry> parseTree(const string& sha1_hash, bool nameOnly, string objectPath) {

    // Check if the object file exists
    if (!filesystem::exists(objectPath)) {
        if(trySubTree(".mygit/objects/", sha1_hash , objectPath)== 0) {
            cerr << "Tree object not found." << endl;
            return {};
        }
    }

    // Read the tree object
    ifstream file(objectPath, ios::binary);
    
    string header;
    getline(file, header); // Read the header line        
    string type = splitFromDelimiter(header.c_str(),' ')[0];
    if(type != "tree") {
        cerr << "given Sha1 not a Tree object." << endl;
        return {};
    }
    


    stringstream buffer;
    buffer << file.rdbuf();
    string treeData = buffer.str();

    vector<TreeEntry> entries;
    istringstream stream(treeData);

    while (stream) {
        TreeEntry entry;
        // Read mode (permissions)
        stream >> entry.mode;
        if (entry.mode.empty()) break;

        // Read type
        stream >> entry.type;

        // Read SHA-1 hash
        stream >> entry.sha1;

        // Read name (the rest of the line) 

        getline(stream >> ws, entry.name);

        // Appending '/' if entry type is "tree"
        if (nameOnly && entry.type == "tree") {
            entry.name += "/";  // This updates entry.name
        }


        entries.push_back(entry);
    }

    return entries;
}

// Function to display tree contents
vector<TreeEntry> lsTree(const string& sha1_hash, bool nameOnly, bool printToScreen, string objectPath) {
    
    if(objectPath == "") {
        objectPath = ".mygit/objects/" + sha1_hash + '/' + sha1_hash;
    }

    vector<TreeEntry> entries = parseTree(sha1_hash, nameOnly, objectPath);

    if(printToScreen) {
        for (const auto& entry : entries) {
            if (nameOnly) {
                cout << entry.name << endl;
            } else {
                cout << entry.mode << " " << entry.type << " " << entry.sha1 << " " << entry.name << endl;
            }
        }
    }

    return entries;
}



void getDecomFromVector(string &objectPath) {
    getDecompressedContent(objectPath);
}

void catFile(const string& flag, string sha1_hash) {
    // string objectPath = ".mygit/objects/" + sha1_hash;
    // sha1_hash = splitFromDelimiter (sha1_hash, '/').back();
    // Check if the object file exists
    string dirPath = ".mygit/objects/";
    string objectPath = findFileRecursively(dirPath, sha1_hash);
    if ( objectPath == "") {
        cerr << "Object not found." << endl;
        return;
    }


    // Handle the flag
     if (flag == "-p") {
        if (isDirectory(objectPath)) {
            string sha1hash = splitFromDelimiter(objectPath, '/').back();
            objectPath = (objectPath + '/' + sha1hash);
            lsTree( sha1hash, false, true, objectPath);
        }
        else
            getDecomFromVector(objectPath);
            // getDecompressedContent(objectPath);
    } else if (flag == "-s") {
         // Check if the path is a directory
        if (fs::is_directory(objectPath)) {
            objectPath = objectPath + '/' + splitFromDelimiter(objectPath, '/').back();
        }
        
        ifstream file(objectPath, ios::binary);
        if (!file) {
            cerr << "Error opening object file." << endl;
            return;
        }
        string header;
        getline(file, header);
        string size = splitFromDelimiter(header.c_str(),' ')[1];
        cout << size << " Bytes" <<endl;
    } else if (flag == "-t") {
        // Show the type of object assuming all are blobs/tree 

        // Check if the path is a directory
        if (fs::is_directory(objectPath)) {
            objectPath = objectPath + '/' + splitFromDelimiter(objectPath, '/').back();
        }
        

        ifstream file(objectPath, ios::binary);
        if (!file) {
            cerr << "Error opening object file." << endl;
            return;
        }
        string header;
        getline(file, header); // Read the first line as the header

        // header = splitFromDelimiter(header, '$')[0];
        // Determine object type
        string type;
        if (header.rfind("tree", 0) == 0) {
            type = "tree";
        } else {
            type = "blob";
        }

        cout <<type<< endl;
    } else {
        cerr << "Invalid flag: " << flag << endl;
    }
}


// Function to write to the index file
void writeIndex(const vector<IndexEntry>& index) {
    ofstream indexFile(".mygit/index", ios::binary);
    for (const auto& entry : index) {
        indexFile << entry.sha1 << " " << entry.name << endl;
    }
}

// Function to add files to the staging area

//currently overwriting, need to handle append if file already had hash.
void addFiles(const vector<string>& files, string currProjectPath) {
    vector<IndexEntry> indexEntries;
    unordered_map<string,string> existingFiles;

    // Read existing index to avoid duplicates
    ifstream indexFile(".mygit/index");
    string line;
    while (getline(indexFile, line)) {
        stringstream ss(line);
        string sha1, name;
        ss >> sha1 >> name;
        existingFiles.insert({name, sha1});
    }
    int existcnt = 0;

    for (const auto& file : files) {
       
        // if (fs::exists(file) && !existingFiles.count(file)) {
         
            string filePath =file;
            if(!isRegularFile(filePath.c_str())) {
                cerr<< "Error: Not a file or maybe a corrupt file!"<< endl;
                exit(EXIT_FAILURE);
            }
            string sha1_hash = getFileSha1(filePath.c_str());
            indexEntries.push_back({file, sha1_hash});
            if (fs::exists(file) && existingFiles.count(file)) {
                if(existingFiles[file] == sha1_hash)
                    existcnt++;
                else existingFiles[file] = sha1_hash; 
            }
        // }
    }

    if((indexEntries.size() - existcnt) > 0) {

        string base = ".mygit/objects/staged/";
        // Check if the directory exists
        if (fs::exists(base)) {
            // Remove the directory and its contents
            fs::remove_all(base);
            // cout << "Removed existing staging directory: " << base << endl;
        }

        // Create a fresh staging directory
        fs::create_directories(base);
        // cout << "Created fresh staging directory: " << base << endl;

        queue<pair<string,pair<string, string>>>  dirsName;
        string totSize = "";
        vector<string> tmpData = captureDirectoryStructure(currProjectPath, dirsName, totSize);
        string treeData = tmpData[0];
        string treeHash = createTreeObject(treeData, base, true, "", totSize);
        base = ".mygit/objects/staged/" + treeHash + '/';
        writeTreeCompressHelper(base, tmpData[1]);
        checkAndHandleSubDirs(currProjectPath, base,dirsName);
    }
    
    for ( auto it : indexEntries ) {
        existingFiles[it.name] = it.sha1;
    }
    long long indexEntrycount = indexEntries.size();
    
    vector<IndexEntry> indEntries;
    for (auto it = existingFiles.begin() ; it != existingFiles.end() ; it++) {
        if (fs::exists(it->first)) {
            IndexEntry tmp;
            tmp.name = it->first;
            tmp.sha1 = it->second;
            indEntries.push_back(tmp);
        }
        else indexEntrycount--;
    }
    
    // Write to index file
    writeIndex(indEntries);


    // cout << indexEntrycount << " | " << existcnt << " | ";
    cout << "Staged " << abs(indexEntrycount - existcnt)<< " files." << endl;
}

void commitChanges(const string& message, string currProjectPath) {
    // Read the staged files from the index (this would typically be in a structured format)

    //stage index hash it to make commit hash

    string stagedDir = ".mygit/objects/staged/";
    string stageindexPath = ".mygit/index";
    string commitIndexPath = ".mygit/commitIndex";
    string logFilePath = ".mygit/logs";
    string commitPathDir = ".mygit/commit/";

    if (!(filesystem::exists(stagedDir)) || !(filesystem::exists(stageindexPath)) ) {
        cerr << "No changes staged for commit." << endl;
        return;
    } 
    
    if (!fs::exists(commitPathDir)) {
        if (fs::create_directories(commitPathDir)) {}
        else printerror("make sure you started with init command!");
    }

    string stagedTreeHash = "";

    for (const auto& entry : fs::recursive_directory_iterator(stagedDir)) {
        if (entry.is_directory()) {
            stagedTreeHash = entry.path().filename();
            break;
        }
    }

     if(stagedTreeHash == "") {
        cerr << "couldn't find the any staged tree for  commit." << endl;
        return;
    }

    // cout << stagedTreeHash << endl;
    

    string indxsha1 = getFileSha1(stageindexPath.c_str());
    string commitkey = (indxsha1);

    string commitHash = indxsha1; //getContentSha1(commitkey.c_str(), commitkey.size());


    string tmp = "";
    for (const auto& entry : fs::recursive_directory_iterator(commitPathDir)) {
        if(entry.path().filename() == commitHash) {
            tmp = entry.path().filename();
            break;
        }
    }

    if(tmp != "" ) {
        cerr << "Warning: No new Changes to commit" << endl;
    } else {
        copyDirectory(stagedDir, commitPathDir+ commitHash + '/');
        copyFile(stageindexPath.c_str(), (commitPathDir + commitHash + "/index").c_str() );
      
        // Check if HEAD exists and read the parent hash
        string parentHash;
        ifstream headFile(".mygit/HEAD");
        if (headFile) {
            getline(headFile, parentHash);
            headFile.close();
        } else {
            // If HEAD doesn't exist, this is the first commit
            parentHash = ""; // Set parent hash as empty for the first commit
            ofstream headOut(".mygit/HEAD");
            if (headOut) {
                headOut << commitHash; // Initially point HEAD to the new commit
                headOut.close();
            } else {
                cerr << "Error creating HEAD file." << endl;
                return;
            }
        }

        string treeHash = stagedTreeHash;
        Commit commit(treeHash, message, commitHash, parentHash);

        ofstream commitFile((commitPathDir + commitHash + "/commitInfo"), ios::binary);
        if (!commitFile) {
            commitFile.open((commitPathDir + commitHash + "/commitInfo"), ios::binary | ios::trunc); // Open and truncate if it exists
        }

        if (commitFile) {
            commitFile << "commit " << commit.sha << "\n";
            commitFile << "msg " << commit.message << "\n";
            commitFile << "tree " << commit.treeHash << "\n";
            commitFile << "parent " << commit.parentHash << "\n"; // Include parent hash
            commitFile << "timestamp " << commit.timestamp << "\n";
            // commitFile << "username " << commit.usrname << "\n";
            // commitFile << "email " << commit.usremail << "\n";
            commitFile.close();

        } else {
            cerr << "Error creating commit file." << endl;
            return;
        }

        string dataToAppend = commit.sha + " " + commit.message;
        appendToFile(commitIndexPath.c_str() , dataToAppend.c_str());

        // dataToAppend = "Commit_Hash: " + commit.sha + "\n";
        // if(parentHash != "") {
        //     dataToAppend +=  "Parent_Hash: " + commit.parentHash + "\n";
        // }
        // dataToAppend +=  "Commit_Msg: " + commit.message + "\nCommit_Time: " + commit.timestamp + "\nUsername: " + commit.usrname  + "\nEmail: " + commit.usremail;
        // dataToAppend +=  "$";
        // appendToFile(logFilePath.c_str() , dataToAppend.c_str());


        ofstream logFile(logFilePath, ios::binary | ios::app);
        if (!logFile) {
            logFile.open((logFilePath), ios::binary | ios::app); // Open and append to it if it exists
        }

        if (logFile) {
            logFile << "Commit_Hash: " << commit.sha << "\n";
            logFile << "Commit_Msg: " << commit.message << "\n";
            logFile << "Tree_Hash: " << commit.treeHash << "\n";
            if( commit.parentHash  != "")
                logFile << "Parent_Hash: " << commit.parentHash << "\n"; // Include parent hash if applicable
            logFile << "Commit_Time: " << commit.timestamp ;
            logFile << "Username: " << commit.usrname << "\n";
            logFile << "Email: " << commit.usremail << "\n";
            logFile << "$" <<"\n";
            logFile.close();

        } else {
            cerr << "Error creating commit file." << endl;
            return;
        }


        // // Update HEAD to point to the new commit
        ofstream headOut(".mygit/HEAD");
        if (headOut) {
            headOut << commit.sha;
            headOut.close();
        } else {
            cerr << "Error updating HEAD." << endl;
            return;
        }

        cout << "Commit SHA: " << commitHash << endl;
    }
}








void readFileToMap(const string &filePath, unordered_map<string, string> &hashPathMap) {
    ifstream inputFile(filePath);
    if (!inputFile) {
        cerr << "Error opening file: " << filePath << endl;
        return;
    }

    string line;
    while (getline(inputFile, line)) {
        istringstream lineStream(line);
        string hash, path;

        // Read the hash and path from the line
        if (lineStream >> hash >> path) {
            hashPathMap[hash] = path; // Store in the map
        }
    }

    inputFile.close();
}



struct TreeDataEntry {
    string hash; // SHA-256 hash of the file
    string path; // File path to restore
};

void clearWorkingDirectoryExceptMygit() {
    fs::path workingDir = fs::current_path(); // Get the current working directory
    for (const auto& entry : fs::directory_iterator(workingDir)) {
        if (entry.path().filename() != ".mygit") {
            fs::remove_all(entry.path());
            // cout << entry.path()<<endl;
        }
    }
}

void restoreFile(const string& hash, const string& sourcePath, const string& targetPath) {

    string objectPath  = sourcePath;
     if (fs::is_directory(objectPath)) {
            objectPath = objectPath + '/' + splitFromDelimiter(objectPath, '/').back();
        }
        

        ifstream file(objectPath, ios::binary);
        if (!file) {
            cerr << "Error opening object file." << endl;
            return;
        }
        string header;
        getline(file, header); // Read the first line as the header
        // Determine object type
        string type;
        if (header.rfind("tree", 0) == 0) {
            type = "tree";
        } else {
            type = "blob";
        }

        if(type == "blob") {
                writeDecompressedContent(objectPath, targetPath);
        }
        else printerror("cannot write tree");




    // ifstream blobFile(sourcePath, std::ios::binary);
    // if (!blobFile) {
    //     cerr << "Error: Blob not found for hash: " << hash << std::endl;
    //     return;
    // }

    // fs::path target(targetPath);
    // fs::create_directories(target.parent_path());

    // std::ofstream outputFile(targetPath, std::ios::binary);
    // outputFile << blobFile.rdbuf();

    // blobFile.close();
    // outputFile.close();
    // std::cout << "Restored: " << targetPath << std::endl;




    // // Assuming blob files are stored in ".mygit/objects/<hash>"
    // std::ifstream blobFile(".mygit/objects/" + hash, ios::binary);
    // if (!blobFile) {
    //     cerr << "Error: Blob not found for hash: " << hash << endl;
    //     return;
    // }

    // // Create necessary directories
    // fs::path target(targetPath);
    // fs::create_directories(target.parent_path());

    // // Restore the content to the specified path
    // ofstream outputFile(targetPath, ios::binary);
    // outputFile << blobFile.rdbuf(); // Copy the content from the blob to the target file

    // blobFile.close();
    // outputFile.close();
    // cout << "Restored: " << targetPath << endl;
}

void restoreFromTree(string treeHash, string treePath, unordered_map<string,string> &hashPathMap) {
   for (const auto& entry : fs::directory_iterator(treePath)) {
        if (entry.is_directory()) {
            // Recursively call restoreFromTree for subdirectories
            restoreFromTree(treeHash, entry.path().string(), hashPathMap);
        } else if (entry.is_regular_file()) {
            string hash = entry.path().filename().string(); // Assuming the filename is the hash
            auto it = hashPathMap.find(hash);
            if (it != hashPathMap.end()) {
                // Restore file if hash matches
                restoreFile(hash, entry.path().string(), it->second);
            }
        }
    }
}

void checkout(string commitSha) {

    string commitIndexPath = ".mygit/commitIndex";
    string commitPathDir = ".mygit/commit/" + commitSha;

    string indexFile = commitPathDir + '/' + "index";
    string commitInfoPath = commitPathDir + '/' + "commitInfo"; 

    if (!(filesystem::exists(commitPathDir)) || !(filesystem::exists(indexFile)) ) {
        cerr << "No such commit found for given commit-sha." << endl;
        return;
    } 
    

    string treeHash = "";
    string treePath = "";
    for (const auto& entry : fs::recursive_directory_iterator(commitPathDir)) {
        if (entry.is_directory()) {
            treeHash = entry.path().filename();
            treePath = entry.path();
            break;
        }
    }
    if(treeHash == "") {
        cerr << "couldn't find the any tree for commit." << endl;
        return;
    }

    unordered_map<string, string> hashPathMap;
    readFileToMap(indexFile, hashPathMap);

    // Clear the working directory 
    clearWorkingDirectoryExceptMygit();

    // Restore the tree structure
    restoreFromTree(treeHash, treePath, hashPathMap); // Assuming current directory as target


    cout << "Successfully Checked out to commit: " << commitSha << endl;
    // // Update HEAD to point to the new commit
    ofstream headOut(".mygit/HEAD");
    if (headOut) {
        headOut <<commitSha;
        headOut.close();
    } else {
        cerr << "Error updating HEAD." << endl;
        return;
    }
}

// new one


void handleCommands(string cmd, int argc, char const *argv[]) {
    // if(cmd != "init" && !checkInit()){
    //     printerror("Please Initialise Project first, use init command");
    //     exit(EXIT_FAILURE);
    // }

    if (cmd == "init") {
        
        if(argc != 2) {
            cerr<< "Invalid Arguments!!, start with: ./mygit init"<< endl;
            exit(EXIT_FAILURE);
        }
            
        string logInfo;
        int status = init();
        if (status) {
            if(status != -1) {
                logInfo = " Done Initialising Mygit !";
                cout << logInfo << endl;
            }
            exit(EXIT_SUCCESS);
        } else {
            logInfo = "Error while initialising !";
            cout << logInfo << endl;
            exit(EXIT_FAILURE);
        }
    } else if(cmd == "hash-object") {
        
        if(!(argc == 3 || argc == 4)) {
            cerr<< "Invalid Arguments! "<< endl;
            exit(EXIT_FAILURE);
        }

        bool blobWrt = false;
        if(string(argv[2]) == "-w") {
            blobWrt = true;
        }

        
        if(blobWrt && argc != 4) {
            cerr<< "Invalid Arguments! "<< endl;
            exit(EXIT_FAILURE);
        }   

        if(argc == 3) 
            hashObj(argv[2],blobWrt);
        else {
              if(currProjectPath == "" ) { 
                        char buffer[PATH_MAX];
                        getcwd(buffer, sizeof(buffer));
                        string current_path(buffer);
                        currProjectPath = current_path;
                        // ==> /home/adarsh/Desktop/myA4/Assgn4
                    }

            string targetDir = currProjectPath + '/' + argv[3];
            if(!isRegularFile(targetDir.c_str())) {
                if(isDirectory(targetDir)){
                    queue<pair<string,pair<string, string>>>  dirsName;
                    string totSize = "";
                    vector<string> tmpData = captureDirectoryStructure(targetDir, dirsName, totSize);
                    string treeData = tmpData[0];
                    
                    // Need to rectify total size of dir to store as header.
                    // totSize = to_string(stoull(totSize) + getSubDirSize(targetDir, dirsName));
                    string treeHash = createTreeObject(treeData, ".mygit/objects/", true, "", totSize);
                    
                    string base = ".mygit/objects/" + treeHash + '/';
                    writeTreeCompressHelper(base, tmpData[1]);
                    checkAndHandleSubDirs(targetDir, base,dirsName);

                    cout << "Directory Hash: " << treeHash << endl;
                }
                else
                    cerr<< "Error: Either File is corrupt or a special file or not a file/directory."<< endl;    
            }
            else hashObj(argv[3],blobWrt);
        }

    } else if(cmd == "cat-file") {
        if (argc != 4) {
            cerr << "Usage: ./mygit cat-file <flag> <file_sha>" << endl;
            exit(EXIT_FAILURE);
        }

        string flag = argv[2];
        string sha1_hash = argv[3];

        catFile(flag, sha1_hash);

    } else if(cmd == "write-tree") { 

        if(currProjectPath == "" ) { 
            char buffer[PATH_MAX];
            getcwd(buffer, sizeof(buffer));
            string current_path(buffer);
            currProjectPath = current_path;
        }
        queue<pair<string,pair<string, string>>>  dirsName;
        string totSize = "";
        vector<string> tmpData = captureDirectoryStructure(currProjectPath, dirsName, totSize);
        string treeData = tmpData[0];
        
        // Need to rectify total size of dir to store as header.
        // Need to handle the compression data of the files to write, it should be there ?
        // totSize = to_string(stoull(totSize) + getSubDirSize(currProjectPath, dirsName));
        string treeHash = createTreeObject(treeData, ".mygit/objects/", true, "", totSize);
        
        string base = ".mygit/objects/" + treeHash + '/';
        writeTreeCompressHelper(base, tmpData[1]);
        checkAndHandleSubDirs(currProjectPath, base,dirsName);

        cout << "Tree Object SHA-1: " << treeHash << endl;
    } else if(cmd == "ls-tree") { 

        if(currProjectPath == "" ) { 
            char buffer[PATH_MAX];
            getcwd(buffer, sizeof(buffer));
            string current_path(buffer);
            currProjectPath = current_path;
        }


        if(!(argc == 3 || argc == 4)) {
            cerr<< "Invalid Arguments for ls-tree! "<< endl;
            exit(EXIT_FAILURE);
        }

        bool flag = false;
        if(string(argv[2]) == "--name-only") {
            flag = true;
        }

        
        if(flag && argc != 4) {
            cerr<< "invalid arguments with flag! "<< endl;
            exit(EXIT_FAILURE);
        }
             
        if(argc == 3) 
            lsTree(argv[2],flag, true, "");
        else
            lsTree(argv[3],flag, true, "");

       
    } else if (cmd == "add") {
        
        // It should add same tree in object folder as weel/ or maybe allow cat file to access staged area

        if(argc < 3) {
            cerr<< "Invalid Arguments for add"<< endl;
            exit(EXIT_FAILURE);
        }

        vector<string> files;
        
        if(currProjectPath == "" ) { 
            char buffer[PATH_MAX];
            getcwd(buffer, sizeof(buffer));
            string current_path(buffer);
            currProjectPath = current_path;
        }
        if (argc == 3 && string(argv[2]) == ".") {
            // Add all files in the current directory
            getEntries(currProjectPath, files);
            
        } else {
            for (int i = 2; i < argc; ++i) {
                if (argv[i] != ".mygit") 
                    files.push_back(currProjectPath + '/' + argv[i]);
            }
        }
        addFiles(files, currProjectPath);
    } else if (cmd == "commit") {
        if(argc != 2 && argc !=4) {
            cerr<<"Invalid Arguments for commit command" << endl;
            return;
        }
        string message = "Default commit message"; // Default message
        if (argc == 4 && string(argv[2]) == "-m") {
            message = argv[3]; // User-provided message
        }

        if(currProjectPath == "" ) { 
            char buffer[PATH_MAX];
            getcwd(buffer, sizeof(buffer));
            string current_path(buffer);
            currProjectPath = current_path;
        }

        commitChanges(message, currProjectPath);

    }
    else if (cmd == "log") {
        if(argc != 2) {
            cerr<<"Invalid Arguments for log command" << endl;
            return;
        }


        string logFilePath = ".mygit/logs";

        char* buffer = readFileToStr(logFilePath.c_str());
        if(buffer != NULL) {

            vector<string> logs = splitFromDelimiter(buffer, '$');
            logs.pop_back();
            cout << "Logs: "<< endl;

            for(int i = logs.size()-1 ; i>=0 ; i--) {
            
                cout<<logs[i] << endl;
            }
        }
        else 
            printerror("No Logs! ");


    } else if(cmd == "checkout") {
        if (argc != 3) {
            cerr << "Invalid Arguments, Correct Usage: ./mygit checkout <commit_sha>" << endl;
            exit(EXIT_FAILURE);
        }

        string commitSha = argv[2];
        checkout(commitSha); 

    } else {
        cout << "Enter Valid command"<<endl;
        displayHelp();
        exit(EXIT_FAILURE);
    }

}


int main(int argc, char const *argv[]) {
    if(argc < 2) {
        cerr<< "start with: ./mygit init"<< endl;
        exit(EXIT_FAILURE);
    }
    string cmd = argv[1];
    
    handleCommands(cmd,argc, argv);
    return 0;
}
