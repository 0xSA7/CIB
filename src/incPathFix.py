import os
from tempfile import mkstemp
from shutil import move
import re

# parses the directory and builds a map of lib name and path to it
def buildIncludeMap(srcPath, verbose = False):
    headers = {}
    for root, dirs, files in os.walk(srcPath):
        for name in files:
            if root == srcPath:
                print (name, 'in root')
                continue
            if name.endswith('.h'):
                relPath = os.path.relpath(root, srcPath)
                headers[name] = relPath

    if verbose:
        for key, val in headers.items():
            print ('=>', val, key)
    
    return headers

# takes a single file and corrects all the include paths based on parsed headers location
# NOTE: parsing is happening every file. needs to be called once only
def fixHeader(srcPath, srcFileFullPath):
    #do not build headers map every time
    headers = buildIncludeMap(srcPath)
    
    pattern = re.compile("^#include \"(.+)\"")
    

    #Create temp file
    fh, abs_path = mkstemp()
    with open(abs_path,'w') as new_file:
        with open(srcFileFullPath) as old_file:
            for line in old_file:
                #new_file.write(line.replace(pattern, subst))
                #print (line)
                
                match = re.search(pattern, line)
                if match:
                    headerFileName = match.group(1)

                    # check if we have a header path for this file
                    if headerFileName not in headers.keys():
                        print ('header', headerFileName, 'cannot be replaced')
                        new_file.write(line)
                        continue

                    # check if header within the same path
                    headerPath = headers[headerFileName]
                    srcRelFullPath = os.path.relpath(srcFileFullPath, srcPath)
                    (srcRelPath, srcFileName) = os.path.split(srcRelFullPath)
                    print ('src:', srcRelPath, srcFileName)
                    if (headerPath == srcRelPath):
                        print ('src file located at the same place as header. no need to include path')
                        new_file.write(line)
                        continue

                    print ('found line to fix', line, 'h:', headerFileName, headerPath)
                    line = "#include \"{0}\"\n".format(os.path.join(headerPath, headerFileName))

                new_file.write(line)

    os.close(fh)
    #Remove original file
    os.remove(srcFileFullPath)
    #Move new file
    move(abs_path, srcFileFullPath)

# fix includes recursively in .h, .c and .cpp
def fixIncludes(srcPath):
    for root, dirs, files in os.walk(srcPath):
        for name in files:
            if name.endswith('.h') or name.endswith('.c') or name.endswith('.cpp'):
                print ('')
                print ('processing', root, name)
                fixHeader(SRC_PATH, os.path.join(root, name))

    
SRC_PATH = "x:\\Projects\\Verifone\\GIT\\dev-vfiafc\\afcapp\\src"
fixIncludes(SRC_PATH)