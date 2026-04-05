#include "cmd.h"
#include "file_subsystem.h"

//#pragma comment (lib, "./Lib/TextFileWindow.lib")

int GetCommand (char *szCmd)
{
	if (szCmd[0] == 'r'|| szCmd[0] == 'R')
	{
		if (szCmd[1] == 'e' || szCmd[1] == 'E')
		{
			if (szCmd[2] == 'n'|| szCmd[2] == 'N')
			{
				if (szCmd[3] == '\0')
				{
					return REN;
				}
			}

			if (szCmd[2] == 'm'|| szCmd[2] == 'M')
			{
				if (szCmd[3] == '\0')
				{
					return REM;
				}
			}
		}
	}

	if (szCmd[0] == 'c'|| szCmd[0] == 'C')
	{
		if (szCmd[1] == 'r' || szCmd[1] == 'R')
		{
			if (szCmd[2] == 'e'|| szCmd[2] == 'E')
			{
				if (szCmd[3] == 'a'|| szCmd[3] == 'A')
				{
					if (szCmd[4] == 't'|| szCmd[4] == 'T')
					{
						if (szCmd[5] == '\0')
						{
							return CREAT;
						}
					}
				}
			}
		}
		if (szCmd[1] == 'd'|| szCmd[1] == 'D')
		{
			if (szCmd[2] == '\0')
			{
				return CD;
			}
		}
	}

	if (szCmd[0] == 'm'|| szCmd[0] == 'M')
	{
		if (szCmd[1] == 'k' || szCmd[1] == 'K')
		{
			if (szCmd[2] == 'd'|| szCmd[2] == 'D')
			{
				if (szCmd[3] == 'i'|| szCmd[3] == 'I')
				{
					if (szCmd[4] == 'r'|| szCmd[4] == 'R')
					{
						if (szCmd[5] == '\0')
						{
							return MKDIR;
						}
					}
				}
			}
		}
	}

	if (szCmd[0] == 'l'|| szCmd[0] == 'L')
	{
		if (szCmd[1] == 's' || szCmd[1] == 'S')
		{
			if (szCmd[2] == '\0')
			{
				return LS;
			}
		}
	}

	if (szCmd[0] == 'e'|| szCmd[0] == 'E')
	{
		if (szCmd[1] == 'x' || szCmd[1] == 'X')
		{
			if (szCmd[2] == 'i'|| szCmd[2] == 'I')
			{
				if (szCmd[3] == 't' || szCmd[3] == 'T')
				{
					if (szCmd[4] == '\0')
					{
						return EXIT;
					}
				}
			}
		}
	}

	if (szCmd[0] == 'h'|| szCmd[0] == 'H')
	{
		if (szCmd[1] == 'e' || szCmd[1] == 'E')
		{
			if (szCmd[2] == 'l'|| szCmd[2] == 'L')
			{
				if (szCmd[3] == 'p' || szCmd[3] == 'P')
				{
					if (szCmd[4] == '\0')
					{
						return HELP;
					}
				}
			}
		}
	}

	if (szCmd[0] == 'f'|| szCmd[0] == 'F')
	{
		if (szCmd[1] == 'o' || szCmd[1] == 'O')
		{
			if (szCmd[2] == 'r'|| szCmd[2] == 'R')
			{
				if (szCmd[3] == 'm'|| szCmd[3] == 'M')
				{
					if (szCmd[4] == 'a'|| szCmd[4] == 'A')
					{
						if (szCmd[5] == 't' || szCmd[5] == 'T')
						{
							if (szCmd[6] == '\0')
							{
								return FORMAT;
							}
						}
					}
				}
			}
		}
	}

	return -1;
}

int CommandExecute (int iCmd, char *szParameter)
{
	int iPara1 = 0;
	int iPara2 = 0;

	int iCounter = 0;

	switch (iCmd)
	{
		case REN:
		{
			if (szParameter[iCounter] == '#')
			{
				return -1;
			}

			iPara1 = iCounter;
			iCounter = GetNextComponent (szParameter, iCounter);

			if (szParameter[iCounter] == '#')
			{
				return -1;
			}

			iPara2 = iCounter;
			iCounter = GetNextComponent (szParameter, iCounter);

			if (szParameter[iCounter] != '#')
			{
				return -1;
			}

			return Rename (&szParameter[iPara1], &szParameter[iPara2]);
		}

		case REM:
		{
			if (szParameter[iCounter] == '#')
			{
				return -1;
			}

			iPara1 = iCounter;
			iCounter = GetNextComponent (szParameter, iCounter);

			if (szParameter[iCounter] != '#')
			{
				return -1;
			}
		
			return Unlink (&(szParameter[iPara1]));
		}

		case CREAT:
		{
			if (szParameter[iCounter] == '#')
			{
				return -1;
			}

			iPara1 = iCounter;
			iCounter = GetNextComponent (szParameter, iCounter);

			if (szParameter[iCounter] != '#')
			{
				return -1;
			}

			creat (&szParameter[iPara1], PERM_READ | PERM_WRITE | PERM_EXEC);

			break;
		}

		case MKDIR:
		{
			if (szParameter[iCounter] == '#')
			{
				return -1;
			}

			iPara1 = iCounter;
			iCounter = GetNextComponent (szParameter, iCounter);

			if (szParameter[iCounter] != '#')
			{
				return -1;
			}

			mknod (&szParameter[iPara1], FILETYPE_DIR, 0);

			return 0;
		}

		case LS:
		{
			if (szParameter[iCounter] != '#')
			{
				return -1;
			}

			list ();
			return 0;
		}

		case CD:
		{
			if (szParameter[iCounter] == '#')
			{
				return -1;
			}

			iPara1 = iCounter;
			iCounter = GetNextComponent (szParameter, iCounter);

			if (szParameter[iCounter] != '#')
			{
				return -1;
			}

			chdir (&szParameter[iPara1]);
			return 0;
		}

		case FORMAT:
		{
			printf ("\n\nWARNING : Are You Sure You Want To Format The Disk ?\n");
			printf ("[y/n]\n");
			fflush (stdin);
			if (getch () == 'y')
			{
				fclose (fsDevice[0]);
				remove ("./dev");

				printf ("\nThis Dummy Machine Is Formated Now, Every Data Stored In This Machine Is Deleted");
				printf ("\nThe Machine Is Shutting Down.\n");
				printf ("\nPress Any Key To Continue . . .\n");

				getch ();
				exit (1);
			}

			return 0;
		}
	}
}

int FileExecute (char szFile[])
{
	int fd = 0;
	int iCounter = 0;

	int iFileSize = 0;
	char *szFileData = NULL;

	int iFileSizeOut = 0;
	char *szFileDataOut = NULL;

	iCounter = GetNextComponent (szFile, iCounter);
	if (szFile[iCounter] != '#')
	{
		return -1;
	}
	
	fd = open (szFile, O_RDWR, 0);
	if (fd == -1)
	{
		return -1;
	}

	iFileSize = GetMyFileSize (fd);
	szFileData = (char *) malloc (iFileSize+1);		// 1 extra byte for '\0'
	if (NULL == szFileData)
	{
		return -1;
	}

	szFileData[iFileSize] = '\0';

	read (fd, szFileData, iFileSize);
	
	lseek (fd, 0);

	if (OpenFileInWindow (szFile, szFileData, iFileSize, &szFileDataOut, &iFileSizeOut) == 0)
	{
		if (iFileSizeOut < iFileSize)
		{
			if (iFileSizeOut == 0)
			{
				iCounter = ((iFileSize-1)/SIZE_BLOCK) + 1;
			}
			else
			{
				iCounter = (iFileSize-1)/SIZE_BLOCK - (iFileSizeOut-1)/SIZE_BLOCK;
			}

			RemoveCountBlocksOfFile (fd, iCounter);
			ChangeFileSize (fd, iFileSizeOut);
		}

		write (fd, szFileDataOut, iFileSizeOut);

		free (szFileDataOut);
		szFileDataOut = NULL;
	}

	close (fd);
	free (szFileData);
	szFileData = NULL;
	return 0;
}
