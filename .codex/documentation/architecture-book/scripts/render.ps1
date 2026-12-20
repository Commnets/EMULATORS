param([string]$Folder,[switch]$Proof)
$ErrorActionPreference='Stop'
$root=(Resolve-Path $Folder).Path
$names=@('book')
if ($Proof) {$names+='proof'}
foreach ($name in $names) {
    $word=New-Object -ComObject Word.Application
    $word.Visible=$false
    $word.DisplayAlerts=0
    $word.AutomationSecurity=3
    $doc=$null
    try {
        $doc=$word.Documents.Open("$root\$name.docx",$false,$false,$false)
        $null=$doc.Fields.Update()
        $doc.Repaginate()
        $doc.TablesOfContents.Item(1).Update()
        $doc.Repaginate()
        $doc.TablesOfContents.Item(1).UpdatePageNumbers()
        $doc.Save()
        $doc.ExportAsFixedFormat("$root\$name.pdf",17)
    } finally {
        if ($doc) {try {$doc.Close(0)} catch {Write-Warning $_}}
        try {$word.Quit()} catch {Write-Warning $_}
    }
}
