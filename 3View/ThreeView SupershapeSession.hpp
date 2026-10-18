namespace ThreeView {


	class SupershapeSession
		: public Session
	{
	public:

		explicit SupershapeSession(
			Range<Byte const> const & supershapeFile
		);

		void draw();

	private:
		libTFX::ShapeList		myShapeList;
		libTFX::ADF::Supershape	supershape;
	};


} // namespace ThreeView