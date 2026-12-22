pasta = CreateObject("Scripting.FileSystemObject").GetParentFolderName(WScript.ScriptFullName)
CreateObject("WScript.Shell").Run """" & pasta & "\..\FreeTouchDeck-Helper\FreeTouchDeck-Helper.exe""", 0, False
