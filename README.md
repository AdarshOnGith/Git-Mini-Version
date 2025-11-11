# Description
### This is a mini git like vcs based on c++ language

## Commands
printInfo("Available commands:\n");
   - "  init        Initialize a new repository"
   - "  hash-object [-w] <file>     Compute the object ID and optionally write it"
   - "  cat-file <flag> <file_sha>  Display information about a Git object"
   - "  write-tree           Create a tree object from the current directory"
   - "  ls-tree <sha1_hash> [--name-only]    List the contents of a tree object"
   - "  add .   Adds files or directories to the staging area"
   - "  commit [-m] <Commit message>    Creates a commit object, representing a snapshot of the staged changes"
   - "  log  Displays the commit history from the latest commit to the oldest"
   - "  checkout <commit_sha>  restoring the state of the project as it was at that commit"



## How to run
````bash
 g++ main.cpp -o a2 -lssl -lcrypto -lz
  'OR'
  make
````