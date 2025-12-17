#pragma once
#include <vector>
#include <set>
#include <atlimage.h>

// VTK 관련 헤더 파일
#include <vtkSmartPointer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkActor.h>
#include <vtkProperty.h> 
#include <vtkCamera.h>

struct SCharInfo {
    CString m_char;        // 유니코드 형태의 12자리 문자열
    int m_type;            // 활자 모양 번호
    int m_sheet;           // 장 번호
    int m_sx, m_sy;        // 시작 좌표
    int m_line;            // 행 번호
    int m_order;           // 행 내 순서
    int m_width, m_height; // 폭, 높이
};

class CTypeDB {
public:
    int m_nSheet;          // 전체 장수
    int m_nChar;           // 전체 글자 수
    std::vector<SCharInfo> m_Chars;     // 데이터 저장소

    CTypeDB() { m_nSheet = 0; m_nChar = 0; }

    BOOL ReadCSVFile(CString filename); // CSV 파일 읽기 함수(정상적으로 읽어 CTypeDB객체가 구성되면 TRUE 리턴, 실패 시 FALSE 리턴)
};

class CTermDlg : public CDialogEx
{
public:
    CTermDlg(CWnd* pParent = nullptr);
    CBrush m_brushHeader;
    CFont m_fontHeader;
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_TERM_DIALOG };
#endif

    CString GetTypeImagePath(CString strTypeID, int nType); // 이미지 경로 찾는 함수

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

protected:
    HICON m_hIcon;

    // [멤버 변수]
    CString m_strWorkDir;

    CTypeDB m_db;

    CImage m_imgMain;      // 메인 스캔 이미지
    CImage m_imgCharInfo;  // 상단 글자 정보 이미지
    CImage m_imgSelected;  // 하단 선택 글자 이미지

    int m_nCurrentChapter;
    int m_nSelectedIdx;

    // VTK 관련
    vtkSmartPointer<vtkRenderWindow> m_vtkWindow;
    vtkSmartPointer<vtkRenderer> m_vtkRenderer;
    vtkSmartPointer<vtkRenderWindowInteractor> m_vtkInteractor;
    vtkSmartPointer<vtkActor> m_vtkActor;

    // [컨트롤 변수]
    CListCtrl m_listConstituent;

    // [내부 함수]
    void InitListControl();
    void LoadChapterImage(int nChapter);
    void UpdateTypeInfo(int nIdx, BOOL bShowBottomImg = FALSE);
    void UpdateConstituentList(int nIdx);
    void UpdateChapterStats(int nChapter);
    void LoadSTLFile(CString strCharID, int nType);

    virtual BOOL OnInitDialog();

    // [메시지 맵 함수들]
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnBnClickedBtnSearchFolder();
    afx_msg void OnDeltaposSpinChapter(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnDeltaposSpinType(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnNMClickListConstituent(NMHDR* pNMHDR, LRESULT* pResult);

    DECLARE_MESSAGE_MAP()
public:
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
};