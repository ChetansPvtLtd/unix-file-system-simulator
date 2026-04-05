#define		EXIT		0
#define		REN			1
#define		REM			2
#define		CREAT		3
#define		MKDIR		4
#define		LS			5
#define		CD			6
#define		HELP		7

#define		FORMAT		10

int GetCommand (char *szCmd);
int CommandExecute (int iCmd, char *szParameter);
int OpenFileInWindow (char *szFileName, char *szFileData, int iFileSize, char **szFileDataOut, int *iFileSizeOut);
