import os
from os import walk
import re
import json
import datetime

os.chdir(os.path.dirname(__file__))

with open("SerialisationConfig.json", "r") as serialisationConfigFile:
    serialisationConfig = json.loads(serialisationConfigFile.read())

with open("SerialisationData.json", "r") as serialisationDataFile:
    serialisationData = json.loads(serialisationDataFile.read())

with open(serialisationConfig["MethodsTargetFile"], "r") as serialisationMethodsFile:
    serialisationCode = serialisationMethodsFile.read()

scriptLastRan = datetime.datetime.strptime(serialisationData["LastUpdated"], '%Y-%m-%d %H:%M:%S')

fileChecklist = list(serialisationData["FileData"].keys())

for (dirPath, dirNames, fileNames) in walk(serialisationConfig["TargetClassesDirectory"]):
    for fileName in fileNames:
        if not fileName.endswith(".h"):
            continue

        with open(dirPath + "/" + fileName, "r") as file:
            fileText = file.read()

        if fileName not in fileChecklist and serialisationConfig["SerialiseTag"] in fileText:
            serialisationData["FileData"][fileName] = []
        elif fileName in fileChecklist:
            fileChecklist.remove(fileName)
        else:
            continue

        timestamp = os.path.getmtime(dirPath + "/" + fileName)
        lastEditedDate = datetime.datetime.fromtimestamp(timestamp)
        
        if (lastEditedDate < scriptLastRan):
            continue

        classChecklist = list(serialisationData["FileData"][fileName])

        for targetClass in re.findall(r"(?:(?<=class )|(?<=struct ))\w*", fileText):
            serialisationVariables = ""
            deserialisationVariables = ""

            classSearchRegex = re.search("(" + targetClass + r")((.)*?)(};)", fileText, re.S)
            classString = ""

            if classSearchRegex:
                classString = classSearchRegex.group()

            for varLine in re.findall(r"(?<=" + serialisationConfig["SerialiseTag"] + r")((.)*?)(?=;| =)", classString, re.S):
                splitLine = varLine[0].split()

                serialisationVariables += serialisationConfig["VariableTemplate"].format("Serialise", splitLine[-1]) + " "
                deserialisationVariables += serialisationConfig["VariableTemplate"].format("Deserialise", splitLine[-1]) + " "

            if targetClass not in classChecklist and serialisationVariables != "":
                serialisationData["FileData"][fileName].append(targetClass)
            elif targetClass in classChecklist and serialisationVariables == "":
                classChecklist.remove(targetClass)
                serialisationData["FileData"][fileName].remove(targetClass)
            elif targetClass in classChecklist and serialisationVariables != "":
                classChecklist.remove(targetClass)
        
            for functionMatch in reversed(list(re.finditer(r"(template)[^}]*(" + targetClass + r")((.|\n)*?)(\})", serialisationCode))):
                serialisationCode = serialisationCode[:functionMatch.start()] + serialisationCode[functionMatch.end() + 1:]
            
            if serialisationVariables == "":
                continue

            serialiseFuncString = serialisationConfig["SerialiseTemplate"].format(targetClass, serialisationVariables)
            deserialiseFuncString = serialisationConfig["DeserialiseTemplate"].format(targetClass, deserialisationVariables)

            functionInsertionIndex = serialisationCode.find("public:") + 7
            serialisationCode = serialisationCode[:functionInsertionIndex] + "\n" + serialiseFuncString + "\n" + deserialiseFuncString + serialisationCode[functionInsertionIndex:]

        for missingClass in classChecklist:
            for functionMatch in reversed(list(re.finditer(r"(template)[^}]*(" + missingClass + r")((.|\n)*?)(\})", serialisationCode))):
                serialisationCode = serialisationCode[:functionMatch.start()] + serialisationCode[functionMatch.end() + 1:]

            serialisationData["FileData"][fileName].remove(missingClass)

for missingFile in fileChecklist:
    for missingClass in serialisationData["FileData"][missingFile]:
        for functionMatch in reversed(list(re.finditer(r"(template)[^}]*(" + missingClass + r")((.|\n)*?)(\})", serialisationCode))):
            serialisationCode = serialisationCode[:functionMatch.start()] + serialisationCode[functionMatch.end() + 1:]

    del serialisationData["FileData"][missingFile]

for includeMatch in reversed(list(re.finditer(r".*#include \".*\n?", serialisationCode))):
    serialisationCode = serialisationCode[:includeMatch.start()] + serialisationCode[includeMatch.end():]

for requiredInclude in list(serialisationData["FileData"].keys()):
    serialisationCode = "#include \"" + requiredInclude + "\"\n" + serialisationCode

    
with open("SerialisationData.json", "w") as serialisationDataFile:
    serialisationData["LastUpdated"] = datetime.datetime.now().strftime('%Y-%m-%d %H:%M:%S')
    json.dump(serialisationData, serialisationDataFile)

with open(serialisationConfig["MethodsTargetFile"], "w") as serialisationMethodsFile:
    serialisationMethodsFile.write(serialisationCode)