// TermDlg.cpp : 구현 파일
#include "pch.h"
#include "Term.h"
#include "TermDlg.h"
#include "framework.h"
#include <vector>
#include <set>
// VTK 헤더
#include <vtkSTLReader.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkAutoInit.h>
#include <vtkOutputWindow.h>

VTK_MODULE_INIT(vtkRenderingOpenGL2);
VTK_MODULE_INIT(vtkInteractionStyle);
VTK_MODULE_INIT(vtkRenderingFreeType);

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BOOL CTypeDB::ReadCSVFile(CString filename)
{
    m_Chars.clear();
    m_nSheet = 0;
    m_nChar = 0;

    CStdioFile file;
    if (!file.Open(filename, CFile::modeRead | CFile::typeText)) {
        return FALSE;
    }

    CString strLine, strVal;
    file.ReadString(strLine); // 헤더 스킵

    while (file.ReadString(strLine))
    {
        if (strLine.IsEmpty()) continue;
        SCharInfo data;

        AfxExtractSubString(data.m_char, strLine, 0, ',');
        data.m_char.Trim(); data.m_char.Trim(_T('\"'));

        AfxExtractSubString(strVal, strLine, 1, ','); data.m_type = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 2, ','); data.m_sheet = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 3, ','); data.m_sx = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 4, ','); data.m_sy = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 5, ','); data.m_line = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 6, ','); data.m_order = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 7, ','); data.m_width = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 8, ','); data.m_height = _ttoi(strVal);

        if (data.m_sheet > m_nSheet) m_nSheet = data.m_sheet;
        m_Chars.push_back(data);
    }
    file.Close();
    m_nChar = (int)m_Chars.size();

    return TRUE;
}


CTermDlg::CTermDlg(CWnd* pParent)
    : CDialogEx(IDD_TERM_DIALOG, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    m_nCurrentChapter = 1;
    m_nSelectedIdx = -1;
}

void CTermDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_LIST_CONSTITUENT, m_listConstituent);
}

BEGIN_MESSAGE_MAP(CTermDlg, CDialogEx)
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_WM_ERASEBKGND()
    ON_WM_LBUTTONDOWN()
    ON_BN_CLICKED(IDC_BTN_SEARCH_FOLDER, &CTermDlg::OnBnClickedBtnSearchFolder)
    ON_NOTIFY(UDN_DELTAPOS, IDC_SPIN_CHAPTER, &CTermDlg::OnDeltaposSpinChapter)
    ON_NOTIFY(NM_CLICK, IDC_LIST_CONSTITUENT, &CTermDlg::OnNMClickListConstituent)
    ON_NOTIFY(UDN_DELTAPOS, IDC_SPIN_TYPE, &CTermDlg::OnDeltaposSpinType)
    ON_WM_CTLCOLOR()
END_MESSAGE_MAP()

BOOL CTermDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    vtkOutputWindow::SetGlobalWarningDisplay(0);
    SetIcon(m_hIcon, TRUE);
    SetIcon(m_hIcon, FALSE);

    InitListControl();

    // VTK 초기화
    CWnd* pPic = GetDlgItem(IDC_PIC_VTK);
    if (pPic)
    {
        m_vtkWindow = vtkSmartPointer<vtkRenderWindow>::New();
        m_vtkRenderer = vtkSmartPointer<vtkRenderer>::New();
        m_vtkInteractor = vtkSmartPointer<vtkRenderWindowInteractor>::New();

        m_vtkWindow->SetParentId(pPic->GetSafeHwnd());

        CRect rect;
        pPic->GetClientRect(&rect);
        m_vtkWindow->SetSize(rect.Width(), rect.Height());
        m_vtkWindow->SetPosition(0, 0);

        m_vtkWindow->AddRenderer(m_vtkRenderer);
        m_vtkInteractor->SetRenderWindow(m_vtkWindow);

        m_vtkRenderer->SetBackground(0.9, 0.9, 0.9);
        m_vtkWindow->Render();
    }

    m_brushHeader.CreateSolidBrush(RGB(240, 240, 245));

    m_fontHeader.CreateFont(30, 0, 0, 0, FW_BOLD, FALSE, FALSE, 0,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, _T("맑은 고딕"));

    GetDlgItem(IDC_STATIC_HEADER)->SetFont(&m_fontHeader);

    return TRUE;
}

void CTermDlg::InitListControl()
{
    m_listConstituent.SetExtendedStyle(LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    m_listConstituent.ModifyStyle(0, LVS_NOCOLUMNHEADER);

    m_listConstituent.InsertColumn(0, _T(""), LVCFMT_CENTER, 50);
    m_listConstituent.InsertColumn(1, _T(""), LVCFMT_CENTER, 50);
    m_listConstituent.InsertColumn(2, _T(""), LVCFMT_CENTER, 50);

    COLORREF skyBlue = RGB(240, 240, 245);
    m_listConstituent.SetBkColor(skyBlue);
    m_listConstituent.SetTextBkColor(skyBlue);
}

// 폴더 열기 버튼
void CTermDlg::OnBnClickedBtnSearchFolder()
{
    CFolderPickerDialog dlg(NULL, 0, this, 0);
    if (dlg.DoModal() != IDOK) return;
    m_strWorkDir = dlg.GetPathName();

    int nPos = m_strWorkDir.ReverseFind('\\');
    CString strBookName = (nPos != -1) ? m_strWorkDir.Mid(nPos + 1) : m_strWorkDir;
    CComboBox* pCombo = (CComboBox*)GetDlgItem(IDC_EDIT_BOOK_NAME);
    if (pCombo)
    {
        int nIdx = pCombo->FindStringExact(-1, strBookName);
        if (nIdx == CB_ERR) {
            nIdx = pCombo->AddString(strBookName);
        }
        pCombo->SetCurSel(nIdx);
    }
    BeginWaitCursor();

    CString csvPath;
    csvPath.Format(_T("%s\\typeDB.csv"), m_strWorkDir);

    if (GetFileAttributes(csvPath) == INVALID_FILE_ATTRIBUTES) {
        EndWaitCursor();
        AfxMessageBox(_T("선택한 폴더에 typeDB.csv 파일이 없습니다."));
        return;
    }

    if (!m_db.ReadCSVFile(csvPath)) {
        EndWaitCursor();
        AfxMessageBox(_T("CSV 파일을 읽는데 실패했습니다."));
        return;
    }

    // 통계 계산
    std::set<CString> setBookKind; // 글자 종류
    std::set<CString> setBookType; // 활자 종류 (글자ID + 타입번호)

    for (const auto& d : m_db.m_Chars) {
        setBookKind.insert(d.m_char);

        CString strUniqueType;
        strUniqueType.Format(_T("%s_%d"), d.m_char, d.m_type);
        setBookType.insert(strUniqueType);
    }

    int nImageFileCount = 0;
    CFileFind finder;
    CString strScanPath;
    strScanPath.Format(_T("%s\\01_scan\\*.jpg"), m_strWorkDir);

    BOOL bWorking = finder.FindFile(strScanPath);
    while (bWorking)
    {
        bWorking = finder.FindNextFile();
        if (finder.IsDots() || finder.IsDirectory()) continue;
        nImageFileCount++;
    }
    finder.Close();

    if (nImageFileCount < 1) nImageFileCount = 1;
    if (nImageFileCount > m_db.m_nSheet) m_db.m_nSheet = nImageFileCount;
    if (m_db.m_nSheet < 1) m_db.m_nSheet = 1;

    // 통계 UI 업데이트
    CString strStat;
    strStat.Format(_T("%d 개"), m_db.m_nChar);
    SetDlgItemText(IDC_STATIC_BOOK_COUNT, strStat);

    strStat.Format(_T("%d 종"), (int)setBookKind.size());
    SetDlgItemText(IDC_STATIC_BOOK_KIND, strStat);

    strStat.Format(_T("%d 개"), (int)setBookType.size());
    SetDlgItemText(IDC_STATIC_BOOK_TYPE, strStat);

    CSpinButtonCtrl* pSpin = (CSpinButtonCtrl*)GetDlgItem(IDC_SPIN_CHAPTER);
    if (pSpin) {
        pSpin->SetRange32(1, m_db.m_nSheet);
        pSpin->SetPos32(1);
    }

    m_nCurrentChapter = 1;
    SetDlgItemInt(IDC_EDIT_CHAPTER_NUM, 1);

    EndWaitCursor(); // 로딩 완료 후 커서 복귀
    LoadChapterImage(1);
}

void CTermDlg::UpdateChapterStats(int nChapter)
{
    int nChapterCount = 0;
    std::set<CString> setChapterKind;
    std::set<CString> setChapterType;

    for (const auto& d : m_db.m_Chars) {
        if (d.m_sheet == nChapter) {
            nChapterCount++;
            setChapterKind.insert(d.m_char);
            CString strUniqueType;
            strUniqueType.Format(_T("%s_%d"), d.m_char, d.m_type);
            setChapterType.insert(strUniqueType);
        }
    }

    CString strStat;
    strStat.Format(_T("%d 개"), nChapterCount);
    SetDlgItemText(IDC_STATIC_CHAPTER_COUNT, strStat);

    strStat.Format(_T("%d 종"), (int)setChapterKind.size());
    SetDlgItemText(IDC_STATIC_CHAPTER_KIND, strStat);

    strStat.Format(_T("%d 개"), (int)setChapterType.size());
    SetDlgItemText(IDC_STATIC_CHAPTER_TYPE, strStat);
}

void CTermDlg::LoadChapterImage(int nChapter)
{
    if (!m_imgMain.IsNull()) m_imgMain.Destroy();
    m_nCurrentChapter = nChapter;

    CString path;
    path.Format(_T("%s\\01_scan\\%03d.jpg"), m_strWorkDir, nChapter);
    HRESULT hr = m_imgMain.Load(path);
    if (FAILED(hr)) {
        path.Format(_T("%s\\01_scan\\%03d.png"), m_strWorkDir, nChapter);
        hr = m_imgMain.Load(path);
    }

    if (FAILED(hr)) {
        CString msg;
        msg.Format(_T("이미지를 찾을 수 없습니다:\n%s"), path);
        AfxMessageBox(msg);
    }

    // 해당 장의 첫 번째 글자 자동 선택
    m_nSelectedIdx = -1;
    for (size_t i = 0; i < m_db.m_Chars.size(); i++) {
        if (m_db.m_Chars[i].m_sheet == nChapter) {
            m_nSelectedIdx = (int)i;
            break;
        }
    }

    UpdateTypeInfo(m_nSelectedIdx, FALSE);
    UpdateChapterStats(nChapter);
    SetDlgItemInt(IDC_EDIT_CHAPTER_NUM, nChapter);
    Invalidate(FALSE);
}

void CTermDlg::OnDeltaposSpinChapter(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMUPDOWN pNMUpDown = reinterpret_cast<LPNMUPDOWN>(pNMHDR);
    CSpinButtonCtrl* pSpin = (CSpinButtonCtrl*)GetDlgItem(IDC_SPIN_CHAPTER);
    int nMin = 1, nMax = 1;
    if (pSpin) {
        pSpin->GetRange32(nMin, nMax);
    }

    int nNextPage = m_nCurrentChapter;
    if (pNMUpDown->iDelta > 0) nNextPage++;
    else if (pNMUpDown->iDelta < 0) nNextPage--;

    if (nNextPage < nMin) nNextPage = nMin;
    if (nNextPage > nMax) nNextPage = nMax;

    if (nNextPage != m_nCurrentChapter) {
        m_nCurrentChapter = nNextPage;
        LoadChapterImage(m_nCurrentChapter);

        if (pSpin) pSpin->SetPos32(m_nCurrentChapter);
        SetDlgItemInt(IDC_EDIT_CHAPTER_NUM, m_nCurrentChapter);
    }
    *pResult = 0;
}

BOOL CTermDlg::OnEraseBkgnd(CDC* pDC)
{
    return TRUE;
}

void CTermDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this);
        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;
        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CPaintDC dc(this); // 실제 화면 DC

        CRect rcClient;
        GetClientRect(&rcClient);

        // 1. 메모리 DC 생성
        CDC memDC;
        memDC.CreateCompatibleDC(&dc);

        // 2. 메모리 비트맵 생성
        CBitmap memBitmap;
        memBitmap.CreateCompatibleBitmap(&dc, rcClient.Width(), rcClient.Height());

        // 3. 메모리 DC에 비트맵 선택
        CBitmap* pOldBitmap = memDC.SelectObject(&memBitmap);

        // 4. 배경을 회색으로 칠하기
        memDC.FillSolidRect(rcClient, GetSysColor(COLOR_3DFACE));

        // 5. 모든 그리기를 'memDC'에 수행
        // (1) 메인 책 이미지 그리기
        CWnd* pWndMain = GetDlgItem(IDC_STATIC_MAIN_VIEW);
        if (pWndMain && !m_imgMain.IsNull())
        {
            CRect rectView;
            pWndMain->GetWindowRect(&rectView);
            ScreenToClient(&rectView);

            memDC.SetStretchBltMode(HALFTONE);
            m_imgMain.Draw(memDC.m_hDC, rectView); // dc -> memDC

            CPen penRed(PS_SOLID, 3, RGB(255, 0, 0));
            CPen penGreen(PS_SOLID, 1, RGB(0, 255, 0));

            double scaleX = (double)rectView.Width() / m_imgMain.GetWidth();
            double scaleY = (double)rectView.Height() / m_imgMain.GetHeight();

            CGdiObject* pOldBrush = memDC.SelectStockObject(NULL_BRUSH); // dc -> memDC
            CPen* pOldPen = memDC.SelectObject(&penGreen); // dc -> memDC

            for (size_t i = 0; i < m_db.m_Chars.size(); i++)
            {
                if (m_db.m_Chars[i].m_sheet != m_nCurrentChapter) continue;

                CRect rcChar;
                rcChar.left = rectView.left + (int)(m_db.m_Chars[i].m_sx * scaleX);
                rcChar.top = rectView.top + (int)(m_db.m_Chars[i].m_sy * scaleY);
                rcChar.right = rcChar.left + (int)(m_db.m_Chars[i].m_width * scaleX);
                rcChar.bottom = rcChar.top + (int)(m_db.m_Chars[i].m_height * scaleY);

                if ((int)i == m_nSelectedIdx) {
                    memDC.SelectObject(&penRed);
                    memDC.Rectangle(rcChar);
                    memDC.SelectObject(&penGreen);
                }
                else {
                    memDC.Rectangle(rcChar);
                }
            }
            memDC.SelectObject(pOldPen);
            memDC.SelectObject(pOldBrush);
        }

        // (2) 상단 글자 정보 이미지 그리기
        if (!m_imgCharInfo.IsNull()) {
            CWnd* pWndTop = GetDlgItem(IDC_STATIC_CHAR_IMG);
            if (pWndTop) {
                CRect rectTop;
                pWndTop->GetWindowRect(&rectTop);
                ScreenToClient(&rectTop);
                memDC.SetStretchBltMode(HALFTONE);
                m_imgCharInfo.Draw(memDC.m_hDC, rectTop);
            }
        }

        // (3) 하단 선택 글자 이미지 그리기
        if (!m_imgSelected.IsNull()) {
            CWnd* pWndBot = GetDlgItem(IDC_PIC_SELECTED_CHAR);
            if (pWndBot) {
                CRect rectBot;
                pWndBot->GetWindowRect(&rectBot);
                ScreenToClient(&rectBot);
                memDC.SetStretchBltMode(HALFTONE);
                m_imgSelected.Draw(memDC.m_hDC, rectBot);
            }
        }

        // 6. 메모리 DC의 그림을 실제 화면으로 고속 복사 (BitBlt)
        dc.BitBlt(0, 0, rcClient.Width(), rcClient.Height(), &memDC, 0, 0, SRCCOPY);

        // 7. 리소스 해제
        memDC.SelectObject(pOldBitmap);
    }
}

void CTermDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
    CWnd* pWnd = GetDlgItem(IDC_STATIC_MAIN_VIEW);
    if (!pWnd || m_imgMain.IsNull()) {
        CDialogEx::OnLButtonDown(nFlags, point);
        return;
    }

    CRect rectView;
    pWnd->GetWindowRect(&rectView);
    ScreenToClient(&rectView);

    if (rectView.PtInRect(point))
    {
        double scaleX = (double)m_imgMain.GetWidth() / rectView.Width();
        double scaleY = (double)m_imgMain.GetHeight() / rectView.Height();

        int imgX = (int)((point.x - rectView.left) * scaleX);
        int imgY = (int)((point.y - rectView.top) * scaleY);

        int oldSelected = m_nSelectedIdx;
        m_nSelectedIdx = -1;

        for (size_t i = 0; i < m_db.m_Chars.size(); i++)
        {
            if (m_db.m_Chars[i].m_sheet != m_nCurrentChapter) continue;

            CRect rcOrg(m_db.m_Chars[i].m_sx, m_db.m_Chars[i].m_sy,
                m_db.m_Chars[i].m_sx + m_db.m_Chars[i].m_width,
                m_db.m_Chars[i].m_sy + m_db.m_Chars[i].m_height);

            if (rcOrg.PtInRect(CPoint(imgX, imgY)))
            {
                m_nSelectedIdx = (int)i;
                UpdateTypeInfo(m_nSelectedIdx, FALSE);
                break;
            }
        }
        if (m_nSelectedIdx != oldSelected) Invalidate(FALSE);
    }
    CDialogEx::OnLButtonDown(nFlags, point);
}

void CTermDlg::OnNMClickListConstituent(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
    int nItem = pNMItemActivate->iItem;
    if (nItem != -1)
    {
        int nDataIdx = (int)m_listConstituent.GetItemData(nItem);
        if (nDataIdx >= 0 && nDataIdx < (int)m_db.m_Chars.size())
        {
            if (m_db.m_Chars[nDataIdx].m_sheet != m_nCurrentChapter) {
                LoadChapterImage(m_db.m_Chars[nDataIdx].m_sheet);
            }

            m_nSelectedIdx = nDataIdx;
            UpdateTypeInfo(m_nSelectedIdx, TRUE);
            Invalidate(FALSE);
        }
    }
    *pResult = 0;
}

HCURSOR CTermDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}

void CTermDlg::LoadSTLFile(CString strCharID, int nType)
{
    if (!m_vtkRenderer) return;
    if (m_vtkInteractor && !m_vtkInteractor->GetInitialized()) m_vtkInteractor->Initialize();

    if (m_vtkActor) {
        m_vtkRenderer->RemoveActor(m_vtkActor);
        m_vtkActor = nullptr;
    }

    CString strSTLPath;
    strSTLPath.Format(_T("%s\\04_3d\\%s_%d.stl"), m_strWorkDir, strCharID, nType);

    if (GetFileAttributes(strSTLPath) == INVALID_FILE_ATTRIBUTES) {
        strSTLPath.Format(_T("%s\\04_3d\\%s.stl"), m_strWorkDir, strCharID);
    }

    vtkSmartPointer<vtkSTLReader> reader = vtkSmartPointer<vtkSTLReader>::New();
    CT2A asciiPath(strSTLPath, CP_UTF8);
    reader->SetFileName(asciiPath);
    reader->Update();

    if (reader->GetOutput()->GetNumberOfPoints() == 0) {
        CT2A ansiPath(strSTLPath, CP_ACP);
        reader->SetFileName(ansiPath);
        reader->Update();
    }

    if (reader->GetOutput()->GetNumberOfPoints() > 0) {
        vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(reader->GetOutputPort());

        m_vtkActor = vtkSmartPointer<vtkActor>::New();
        m_vtkActor->SetMapper(mapper);
        m_vtkActor->SetScale(-1.0, 1.0, 1.0);

        vtkProperty* prop = m_vtkActor->GetProperty();

        prop->SetColor(0.9, 0.9, 0.9); // 1. 색상
        prop->SetAmbient(0.25);        // 2. 주변광
        prop->SetDiffuse(0.7);         // 3. 확산광
        prop->SetSpecular(0.3);        // 4. 반사광
        prop->SetSpecularPower(25.0);
        prop->ShadingOn();

        m_vtkRenderer->AddActor(m_vtkActor);
        m_vtkRenderer->ResetCamera();

        vtkCamera* camera = m_vtkRenderer->GetActiveCamera();
        camera->Azimuth(-30);
        camera->Elevation(30);

        m_vtkRenderer->ResetCameraClippingRange();
    }

    DWORD dwColor = GetSysColor(COLOR_3DFACE);
    double r = GetRValue(dwColor) / 255.0;
    double g = GetGValue(dwColor) / 255.0;
    double b = GetBValue(dwColor) / 255.0;

    m_vtkRenderer->SetBackground(r, g, b);

    m_vtkWindow->Render();
}

void CTermDlg::UpdateConstituentList(int nIdx)
{
    m_listConstituent.DeleteAllItems();
    if (nIdx < 0 || nIdx >= m_db.m_Chars.size()) return;

    CString strTargetID = m_db.m_Chars[nIdx].m_char;

    int nListRow = 0;
    int nSelectRow = -1;
    for (size_t i = 0; i < m_db.m_Chars.size(); i++)
    {
        if (m_db.m_Chars[i].m_char == strTargetID)
        {
            CString strTemp;
            strTemp.Format(_T("%d"), m_db.m_Chars[i].m_sheet);
            m_listConstituent.InsertItem(nListRow, strTemp);

            strTemp.Format(_T("%d"), m_db.m_Chars[i].m_line);
            m_listConstituent.SetItemText(nListRow, 1, strTemp);

            strTemp.Format(_T("%d"), m_db.m_Chars[i].m_order);
            m_listConstituent.SetItemText(nListRow, 2, strTemp);

            m_listConstituent.SetItemData(nListRow, (DWORD_PTR)i);
            if ((int)i == nIdx) nSelectRow = nListRow;
            nListRow++;
        }
    }

    if (nSelectRow != -1) {
        m_listConstituent.SetItemState(nSelectRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        m_listConstituent.EnsureVisible(nSelectRow, FALSE);
    }
}

CString CTermDlg::GetTypeImagePath(CString strTypeID, int nType)
{
    CString strRootFolder;
    CString strTypeStr;
    strTypeStr.Format(_T("%d"), nType);

    // 1. 해당 타입(숫자) 폴더 내 검색
    CString strSearchPath;
    strSearchPath.Format(_T("%s\\03_type\\%s\\%d\\*.*"), (LPCTSTR)m_strWorkDir, (LPCTSTR)strTypeID, nType);

    CFileFind finder;
    BOOL bWorking = finder.FindFile(strSearchPath);
    while (bWorking) {
        bWorking = finder.FindNextFile();
        if (finder.IsDots() || finder.IsDirectory()) continue;

        CString ext = finder.GetFileName().Right(4);
        if (ext.CompareNoCase(_T(".jpg")) == 0 || ext.CompareNoCase(_T(".png")) == 0) {
            CString path = finder.GetFilePath();
            finder.Close();
            return path;
        }
    }
    finder.Close();
    return _T("");
}

// 모든 정보 업데이트 함수
void CTermDlg::UpdateTypeInfo(int nIdx, BOOL bShowBottomImg)
{
    if (nIdx < 0 || nIdx >= (int)m_db.m_Chars.size()) {
        if (!m_imgCharInfo.IsNull()) m_imgCharInfo.Destroy();
        if (!m_imgSelected.IsNull()) m_imgSelected.Destroy();
        m_listConstituent.DeleteAllItems();
        return;
    }

    const auto& d = m_db.m_Chars[nIdx];

    // 1. 순서 및 텍스트 정보 갱신
    int nTotalSameType = 0;
    int nMyRank = 0;

    for (size_t i = 0; i < m_db.m_Chars.size(); i++) {
        if (m_db.m_Chars[i].m_char == d.m_char) {
            nTotalSameType++;
            if ((int)i == nIdx) {
                nMyRank = nTotalSameType;
            }
        }
    }

    CSpinButtonCtrl* pSpinType = (CSpinButtonCtrl*)GetDlgItem(IDC_SPIN_TYPE);

    if (pSpinType) {
        pSpinType->SetRange32(1, nTotalSameType);
        pSpinType->SetPos32(nMyRank);
    }

    SetDlgItemInt(IDC_EDIT_TYPE_NUM, nMyRank);
    CString strTotal;
    strTotal.Format(_T("/ %d개"), nTotalSameType);
    SetDlgItemText(IDC_STATIC_TYPE_TOTAL, strTotal);

    SetDlgItemText(IDC_STATIC_UNICODE_TEXT, d.m_char);
    CString strPos;
    strPos.Format(_T("%d장 %d행 %d번"), d.m_sheet, d.m_line, d.m_order);
    SetDlgItemText(IDC_STATIC_POS_TEXT, strPos);

    // 2. 이미지 로드 처리
    CString strImgPath = GetTypeImagePath(d.m_char, d.m_type);

    // 글자 정보
    if (!m_imgCharInfo.IsNull()) m_imgCharInfo.Destroy();
    if (!strImgPath.IsEmpty()) m_imgCharInfo.Load(strImgPath);

    // 선택 글자
    if (bShowBottomImg) {
        if (!m_imgSelected.IsNull()) m_imgSelected.Destroy();
        if (!strImgPath.IsEmpty()) m_imgSelected.Load(strImgPath);
    }

    // 3. 리스트 및 3D 모델
    UpdateConstituentList(nIdx);
    LoadSTLFile(d.m_char, d.m_type);

    Invalidate(FALSE);
}

void CTermDlg::OnDeltaposSpinType(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMUPDOWN pNMUpDown = reinterpret_cast<LPNMUPDOWN>(pNMHDR);
    if (m_nSelectedIdx < 0 || m_nSelectedIdx >= m_db.m_Chars.size()) return;

    CString strTargetID = m_db.m_Chars[m_nSelectedIdx].m_char;

    std::vector<int> vecSameTypeIndices;
    int nCurrentRankIndex = -1;

    for (size_t i = 0; i < m_db.m_Chars.size(); i++) {
        if (m_db.m_Chars[i].m_char == strTargetID) {
            vecSameTypeIndices.push_back((int)i);
            if ((int)i == m_nSelectedIdx) nCurrentRankIndex = (int)vecSameTypeIndices.size() - 1;
        }
    }

    if (vecSameTypeIndices.empty() || nCurrentRankIndex == -1) return;

    int nNextRankIndex = nCurrentRankIndex;
    if (pNMUpDown->iDelta > 0) nNextRankIndex++;
    else if (pNMUpDown->iDelta < 0) nNextRankIndex--;

    if (nNextRankIndex >= (int)vecSameTypeIndices.size())
        nNextRankIndex = (int)vecSameTypeIndices.size() - 1;
    if (nNextRankIndex < 0) nNextRankIndex = 0;

    if (nNextRankIndex == nCurrentRankIndex) {
        *pResult = 0;
        return;
    }

    int nNewDataIdx = vecSameTypeIndices[nNextRankIndex];

    if (m_db.m_Chars[nNewDataIdx].m_sheet != m_nCurrentChapter) {
        LoadChapterImage(m_db.m_Chars[nNewDataIdx].m_sheet);
    }

    m_nSelectedIdx = nNewDataIdx;
    UpdateTypeInfo(m_nSelectedIdx, TRUE);
    *pResult = 0;
}
HBRUSH CTermDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    HBRUSH hbr = CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);

        if (pWnd->GetDlgCtrlID() == IDC_STATIC_HEADER)
        {
            pDC->SetBkMode(TRANSPARENT);

            pDC->SetTextColor(RGB(0, 0, 0));

            return (HBRUSH)m_brushHeader.GetSafeHandle();
        }
    return hbr;
}
