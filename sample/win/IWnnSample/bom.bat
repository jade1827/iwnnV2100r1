
xcopy ..\..\..\src\engine src_bom\src\engine /i /y /e
xcopy ..\..\..\src\extension src_bom\src\extension /i /y /e
xcopy ..\..\..\src\include src_bom\src\include /i /y /e

xcopy ..\..\..\src_wfc\engine src_bom\src_wfc\engine /i /y /e
xcopy ..\..\..\src_wfc\include src_bom\src_wfc\include /i /y /e


cd src_bom
for %%i in (src\engine\*.c) do copy /b /y ..\bom.txt %%i & cmd /c type ..\..\..\..\%%i >> %%i
for %%i in (src\include\*.h) do copy /b /y ..\bom.txt %%i & cmd /c type ..\..\..\..\%%i >> %%i
for %%i in (src\extension\filter\*.*) do copy /b /y ..\bom.txt %%i & cmd /c type ..\..\..\..\%%i >> %%i
for %%i in (src\extension\giji\*.*) do copy /b /y ..\bom.txt %%i & cmd /c type ..\..\..\..\%%i >> %%i

for %%i in (src_wfc\engine\*.c) do copy /b /y ..\bom.txt %%i & cmd /c type ..\..\..\..\%%i >> %%i
for %%i in (src_wfc\include\*.h) do copy /b /y ..\bom.txt %%i & cmd /c type ..\..\..\..\%%i >> %%i

