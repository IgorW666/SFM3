#include <sfm/gui/FeaturesTab.h>

FeaturesTab::FeaturesTab(sfm::app::SfMApplication& app, QWidget* parent) : 
	m_application(app),
    QWidget(parent)
{
    auto* mainLayout = new QVBoxLayout(this);

    auto* topLayout = new QHBoxLayout;

    m_sidebar = new QWidget(this);
    auto* sidebarLayout = new QVBoxLayout(m_sidebar);

    m_descTypeComboBox = new QComboBox(m_sidebar);
    m_featDensityComboBox = new QComboBox(m_sidebar);

	auto* descTypeLabel = new QLabel("Descriptor Type:", m_sidebar);
	auto* featDensityLabel = new QLabel("Feature Density:", m_sidebar);
    
    sidebarLayout->addWidget(descTypeLabel);
	sidebarLayout->addWidget(m_descTypeComboBox); // SIFT, AKAZE..
	sidebarLayout->addWidget(featDensityLabel);
    sidebarLayout->addWidget(m_featDensityComboBox); // DEFAULT, LOW, MEDIUM, HIGH

	m_descTypeComboBox->addItem("SIFT"); // default
	m_descTypeComboBox->addItem("AKAZE");
	
	m_featDensityComboBox->addItem("LOW");
	m_featDensityComboBox->addItem("MEDIUM");
	m_featDensityComboBox->addItem("HIGH");
    m_featDensityComboBox->addItem("DEFAULT"); // default

    // filters
	m_imageFilterComboBox = new QComboBox(m_sidebar);
	auto* imageFilterLabel = new QLabel("Image Filter:", m_sidebar);
	sidebarLayout->addWidget(imageFilterLabel);
	sidebarLayout->addWidget(m_imageFilterComboBox); // CLAHE, NONE

	m_imageFilterComboBox->addItem("CLAHE"); // default
	m_imageFilterComboBox->addItem("NONE");

    // max feats
    m_maxFeatsCheckBox = new QCheckBox(m_sidebar);
    auto* maxFeatsLabel = new QLabel("Max Features Limit:", m_sidebar);
    m_maxFeatsSpinBox = new QSpinBox(m_sidebar);
    //sidebarLayout->addWidget(maxFeatsLabel);
    //sidebarLayout->addWidget(m_maxFeatsCheckBox);
    //sidebarLayout->addWidget(m_maxFeatsSpinBox);

    sidebarLayout->addWidget(maxFeatsLabel);

    auto* maxFeatsRow = new QHBoxLayout;
    maxFeatsRow->addWidget(m_maxFeatsCheckBox);
    maxFeatsRow->addWidget(m_maxFeatsSpinBox);
    sidebarLayout->addLayout(maxFeatsRow);

    m_maxFeatsSpinBox->setSingleStep(500);
    m_maxFeatsSpinBox->setEnabled(false);
    m_maxFeatsSpinBox->setMaximum(1'000'000); // thats actually not that much
    m_maxFeatsSpinBox->setValue(10'000); // 10k was ok and pretty fast. 12.5k was a strong prior

    sidebarLayout->addStretch();

    m_displayArea = new QWidget(this);
    auto* displayLayout = new QVBoxLayout(m_displayArea);

    m_viewList = new QListWidget(m_displayArea);
    displayLayout->addWidget(m_viewList);

    topLayout->addWidget(m_sidebar);
    topLayout->addWidget(m_displayArea);

    m_bottomPanel = new QWidget(this);
    auto* bottomLayout = new QHBoxLayout(m_bottomPanel);

    m_extractFeaturesButton = new QPushButton("Extract", m_bottomPanel);
    bottomLayout->addWidget(m_extractFeaturesButton);

    bottomLayout->addStretch();

    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_bottomPanel);

	connect(m_extractFeaturesButton, &QPushButton::clicked, this, &FeaturesTab::OnExtractBtnClicked);
    connect(m_maxFeatsCheckBox, &QCheckBox::checkStateChanged, this, &FeaturesTab::OnMaxFeatsCheckboxStateChanged);

    {
        m_featDensityComboBox->setCurrentIndex(3); // set DEFAULT
    }
}

void FeaturesTab::RefreshViewList()
{
	m_viewList->clear();

    for (const auto& [id, img] : m_application.Project().images)
    {
        const auto filename = std::filesystem::path(img.path).filename().string();

		auto& features = m_application.Project().features.at(id);

		int numFeatures = static_cast<int>(features.keypoints.size());

        QString itemText = QString("View ID: %1,      Filename: %2,      Features: %3").arg(id).arg(QString::fromStdString(filename)).arg(numFeatures);
        m_viewList->addItem(itemText);
	}    
}

void FeaturesTab::OnExtractBtnClicked()
{
    int featDensity = m_featDensityComboBox->currentIndex();
    int descType = m_descTypeComboBox->currentIndex();          // unused
    int imgFilter = m_imageFilterComboBox->currentIndex();      // unused
    int maxFeats = -1;

    if (m_maxFeatsCheckBox->isChecked()) maxFeats = m_maxFeatsSpinBox->value();

	m_application.ExtractFeatures(featDensity, maxFeats);

	RefreshViewList();
}

void FeaturesTab::OnMaxFeatsCheckboxStateChanged() {
    m_maxFeatsCheckBox->isChecked() ? m_maxFeatsSpinBox->setEnabled(true) : m_maxFeatsSpinBox->setEnabled(false);
}
